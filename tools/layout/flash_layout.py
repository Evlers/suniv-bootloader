"""Parse a product flash layout and generate its firmware artifacts."""

import json
import os
import struct
import zlib


TABLE_MAGIC = 0x31545046  # "FPT1" in little-endian storage
TABLE_VERSION = 1
LAYOUT_SCHEMA_VERSION = 1
TABLE_HEADER_SIZE = 32
TABLE_ENTRY_SIZE = 48
TABLE_MAX_ENTRIES = 16
TABLE_COPY_COUNT = 2
TABLE_PRIORITY_BASE = 1

TYPE_IDS = {
    "bootloader": 1,
    "metadata": 2,
    "app": 3,
    "data": 4,
}
SUBTYPE_IDS = {
    "none": 0,
    "partition_table": 1,
    "factory": 2,
    "logo": 3,
    "filesystem": 4,
    "firmware": 5,
    "recovery": 6,
    "ota": 7,
    "configuration": 8,
    "calibration": 9,
    "certificate": 10,
    "database": 11,
    "resource": 12,
    "user_data": 13,
    "backup": 14,
    "raw": 15,
}
CUSTOM_SUBTYPE_MIN = 128
CUSTOM_SUBTYPE_MAX = 255

FLAG_FLASHABLE = 0x0001
FLAG_PRESERVE = 0x0004
FLAG_BOOTABLE = 0x0008

ROOT_KEYS = {
    "schema_version", "flash", "custom_subtypes", "flash_sets", "partitions",
}
FLASH_KEYS = {"device", "size", "erase_size"}
PARTITION_KEYS = {
    "name", "type", "subtype", "offset", "size", "image", "preserve",
    "bootable", "load_address",
}


def _object(value, label):
    if not isinstance(value, dict):
        raise ValueError("%s must be a JSON object" % label)
    return value


def _check_keys(value, allowed, label):
    unknown = set(value) - allowed
    if unknown:
        raise ValueError(
            "%s contains unknown fields: %s" %
            (label, ", ".join(sorted(unknown))))


def _string(value, label, max_length=None):
    if not isinstance(value, str) or not value:
        raise ValueError("%s must be a non-empty string" % label)
    try:
        value.encode("ascii")
    except UnicodeEncodeError:
        raise ValueError("%s must contain ASCII characters only" % label)
    if max_length is not None and len(value) > max_length:
        raise ValueError("%s exceeds %d characters" % (label, max_length))
    return value


def _identifier(value, label):
    value = _string(value, label, 31)
    if (not value[0].isalpha() or not value[0].islower() or
            any(not (character.islower() or character.isdigit() or
                     character == "_") for character in value)):
        raise ValueError(
            "%s must use lower_snake_case ASCII characters" % label)
    return value


def _size(value, label):
    if isinstance(value, bool) or not isinstance(value, int) or value <= 0:
        raise ValueError("%s must be a positive decimal integer" % label)
    if value > 0xFFFFFFFF:
        raise ValueError("%s exceeds the 32-bit range" % label)
    return value


def _address(value, label):
    if not isinstance(value, str) or not value.lower().startswith("0x"):
        raise ValueError("%s must be a hexadecimal string" % label)
    try:
        result = int(value, 16)
    except ValueError:
        raise ValueError("%s is not a valid hexadecimal address" % label)
    if result < 0 or result > 0xFFFFFFFF:
        raise ValueError("%s exceeds the 32-bit range" % label)
    return result


def _boolean(value, label, default=False):
    if value is None:
        return default
    if not isinstance(value, bool):
        raise ValueError("%s must be true or false" % label)
    return value


def _image_path(value, label, image_root):
    if value is None:
        return None, None
    value = _string(value, label)
    if os.path.isabs(value):
        raise ValueError("%s must be relative to the SCons project root" % label)
    portable = os.path.normpath(value).replace("\\", "/")
    resolved = os.path.abspath(os.path.join(image_root, portable))
    return portable, resolved


def _partition_by_name(layout, name):
    for partition in layout["partitions"]:
        if partition["name"] == name:
            return partition
    raise ValueError("partition %r does not exist" % name)


def _load_flash_sets(document):
    raw_sets = _object(document.get("flash_sets"), "flash_sets")
    flash_sets = {}
    for raw_name, raw_members in raw_sets.items():
        name = _string(raw_name, "flash set name", 31)
        if not isinstance(raw_members, list) or not raw_members:
            raise ValueError("flash_sets.%s must be a non-empty array" % name)
        members = []
        seen = set()
        for index, raw_member in enumerate(raw_members):
            member = _string(
                raw_member, "flash_sets.%s[%d]" % (name, index), 15)
            if member in seen:
                raise ValueError(
                    "flash set %r contains duplicate partition %r" %
                    (name, member))
            seen.add(member)
            members.append(member)
        flash_sets[name] = members
    if "default" not in flash_sets:
        raise ValueError("flash_sets.default is required")
    return flash_sets


def _load_subtype_ids(document):
    raw_subtypes = _object(
        document.get("custom_subtypes", {}), "custom_subtypes")
    subtype_ids = dict(SUBTYPE_IDS)
    used_ids = set(subtype_ids.values())
    for raw_name, raw_id in raw_subtypes.items():
        name = _identifier(raw_name, "custom subtype name")
        if name in subtype_ids:
            raise ValueError("custom subtype %r conflicts with a standard subtype" % name)
        if (isinstance(raw_id, bool) or not isinstance(raw_id, int) or
                raw_id < CUSTOM_SUBTYPE_MIN or raw_id > CUSTOM_SUBTYPE_MAX):
            raise ValueError(
                "custom subtype %r ID must be a decimal integer in %d..%d" %
                (name, CUSTOM_SUBTYPE_MIN, CUSTOM_SUBTYPE_MAX))
        if raw_id in used_ids:
            raise ValueError("duplicate custom subtype ID %d" % raw_id)
        subtype_ids[name] = raw_id
        used_ids.add(raw_id)
    return subtype_ids


def load_layout(path, image_root=None):
    path = os.path.abspath(path)
    image_root = os.path.abspath(image_root or os.getcwd())
    try:
        with open(path, "r", encoding="utf-8") as source:
            document = json.load(source)
    except (OSError, ValueError) as error:
        raise ValueError("cannot read flash layout %s: %s" % (path, error))

    document = _object(document, "flash layout")
    _check_keys(document, ROOT_KEYS, "flash layout")
    if document.get("schema_version") != LAYOUT_SCHEMA_VERSION:
        raise ValueError(
            "unsupported flash layout schema_version %r (expected %d)" %
            (document.get("schema_version"), LAYOUT_SCHEMA_VERSION))
    flash = _object(document.get("flash"), "flash")
    _check_keys(flash, FLASH_KEYS, "flash")
    subtype_ids = _load_subtype_ids(document)
    flash_sets = _load_flash_sets(document)

    flash_size = _size(flash.get("size"), "flash.size")
    erase_size = _size(flash.get("erase_size"), "flash.erase_size")
    flash_device = _string(flash.get("device"), "flash.device", 23)
    if erase_size & (erase_size - 1):
        raise ValueError("flash.erase_size must be a power of two")
    if flash_size % erase_size:
        raise ValueError("flash.size must be erase-block aligned")

    raw_partitions = document.get("partitions")
    if not isinstance(raw_partitions, list) or not raw_partitions:
        raise ValueError("partitions must be a non-empty JSON array")
    if len(raw_partitions) > TABLE_MAX_ENTRIES:
        raise ValueError("partition count exceeds %d" % TABLE_MAX_ENTRIES)

    partitions = []
    names = set()
    image_paths = set()
    for index, raw in enumerate(raw_partitions):
        label = "partitions[%d]" % index
        raw = _object(raw, label)
        _check_keys(raw, PARTITION_KEYS, label)
        name = _string(raw.get("name"), label + ".name", 15)
        if name in names:
            raise ValueError("duplicate partition name %r" % name)
        names.add(name)

        partition_type = _string(raw.get("type"), label + ".type")
        if partition_type not in TYPE_IDS:
            raise ValueError("unknown partition type %r" % partition_type)
        subtype = _string(raw.get("subtype", "none"), label + ".subtype")
        if subtype not in subtype_ids:
            raise ValueError("unknown partition subtype %r" % subtype)

        offset = _address(raw.get("offset"), label + ".offset")
        size = _size(raw.get("size"), label + ".size")
        if offset % erase_size or size % erase_size:
            raise ValueError("partition %s must be erase-block aligned" % name)
        if offset + size > flash_size:
            raise ValueError("partition %s exceeds the flash capacity" % name)

        image, image_path = _image_path(
            raw.get("image"), label + ".image", image_root)
        if image_path is not None:
            image_key = os.path.normcase(image_path)
            if image_key in image_paths:
                raise ValueError("duplicate partition image path %r" % image)
            image_paths.add(image_key)
        preserve = _boolean(raw.get("preserve"), label + ".preserve")
        bootable = _boolean(raw.get("bootable"), label + ".bootable")
        raw_load_address = raw.get("load_address")
        if bootable:
            if partition_type != "app":
                raise ValueError("bootable partition %s must be an App" % name)
            if image is None:
                raise ValueError("bootable partition %s requires an image" % name)
            if preserve:
                raise ValueError("bootable partition %s cannot be preserved" % name)
            load_address = _address(
                raw_load_address, label + ".load_address")
            if load_address == 0 or load_address & 3:
                raise ValueError(
                    "bootable load_address must be nonzero and 4-byte aligned")
            if load_address > 0xFFFFFFFF - size:
                raise ValueError(
                    "bootable Application range exceeds 32-bit address space")
        else:
            if raw_load_address is not None:
                raise ValueError(
                    "%s.load_address requires bootable=true" % label)
            load_address = 0

        partitions.append({
            "name": name,
            "type": partition_type,
            "type_id": TYPE_IDS[partition_type],
            "subtype": subtype,
            "subtype_id": subtype_ids[subtype],
            "offset": offset,
            "size": size,
            "image": image,
            "image_path": image_path,
            "preserve": preserve,
            "bootable": bootable,
            "load_address": load_address,
            "flags": 0,
        })

    ordered = sorted(partitions, key=lambda item: item["offset"])
    for previous, current in zip(ordered, ordered[1:]):
        if previous["offset"] + previous["size"] > current["offset"]:
            raise ValueError(
                "partition %s overlaps %s" %
                (previous["name"], current["name"]))

    layout = {
        "path": path,
        "image_root": image_root,
        "subtype_ids": subtype_ids,
        "flash": {
            "device": flash_device,
            "size": flash_size,
            "erase_size": erase_size,
        },
        "flash_sets": flash_sets,
        "partitions": partitions,
    }

    bootloader_parts = [
        item for item in partitions if item["type"] == "bootloader"]
    if len(bootloader_parts) != 1 or bootloader_parts[0]["offset"] != 0:
        raise ValueError(
            "exactly one Bootloader partition must start at offset zero")
    bootloader = bootloader_parts[0]
    if bootloader["image"] is None or bootloader["preserve"]:
        raise ValueError("Bootloader partition requires a writable image")

    table_parts = [
        item for item in partitions
        if item["subtype"] == "partition_table"]
    if len(table_parts) != 1:
        raise ValueError("exactly one partition table entry is required")
    table = table_parts[0]
    if table["type"] != "metadata" or table["image"] is None:
        raise ValueError("partition table entry requires a metadata image")
    if table["preserve"]:
        raise ValueError("partition table entry cannot be preserved")
    if table["size"] != erase_size * TABLE_COPY_COUNT:
        raise ValueError(
            "partition table must occupy exactly %d erase blocks" %
            TABLE_COPY_COUNT)
    serialized_size = TABLE_HEADER_SIZE + len(partitions) * TABLE_ENTRY_SIZE
    if serialized_size > erase_size:
        raise ValueError("partition table entries do not fit in one copy")

    bootable_parts = [item for item in partitions if item["bootable"]]
    if len(bootable_parts) != 1:
        raise ValueError("exactly one bootable Application is required")
    application = bootable_parts[0]

    logo_parts = [item for item in partitions if item["subtype"] == "logo"]
    if len(logo_parts) > 1:
        raise ValueError("only one Boot Logo partition is supported")
    if logo_parts and logo_parts[0]["type"] != "data":
        raise ValueError("Boot Logo partition must have type data")

    for set_name, members in flash_sets.items():
        for member in members:
            partition = _partition_by_name(layout, member)
            if partition["image"] is None:
                raise ValueError(
                    "flash set %r selects partition %r without an image" %
                    (set_name, member))
            if set_name == "default" and partition["preserve"]:
                raise ValueError(
                    "preserved partition %r cannot be in the default flash set" %
                    member)

    default_names = set(flash_sets["default"])
    required_default = {
        bootloader["name"], table["name"], application["name"]}
    missing = required_default - default_names
    if missing:
        raise ValueError(
            "default flash set is missing required partitions: %s" %
            ", ".join(sorted(missing)))

    for partition in partitions:
        flags = 0
        if partition["image"] is not None:
            flags |= FLAG_FLASHABLE
        if partition["preserve"]:
            flags |= FLAG_PRESERVE
        if partition["bootable"]:
            flags |= FLAG_BOOTABLE
        partition["flags"] = flags

    layout["bootloader"] = bootloader
    layout["application"] = application
    layout["partition_table"] = {
        **table,
        "copies": TABLE_COPY_COUNT,
        "copy_size": erase_size,
    }
    layout["logo"] = logo_parts[0] if logo_parts else None
    return layout


def find_partition(layout, name=None, partition_type=None, subtype=None):
    matches = []
    for partition in layout["partitions"]:
        if name is not None and partition["name"] != name:
            continue
        if partition_type is not None and partition["type"] != partition_type:
            continue
        if subtype is not None and partition["subtype"] != subtype:
            continue
        matches.append(partition)
    if len(matches) != 1:
        raise ValueError("expected one matching partition, found %d" % len(matches))
    return matches[0]


def select_flash_partitions(layout, set_name="default", target=None):
    if target is not None:
        partition = _partition_by_name(layout, target)
        if partition["image"] is None:
            raise ValueError("partition %r has no flash image" % target)
        return [partition]

    members = layout["flash_sets"].get(set_name)
    if members is None:
        raise ValueError(
            "unknown flash set %r; available: %s" %
            (set_name, ", ".join(sorted(layout["flash_sets"]))))
    return [_partition_by_name(layout, name) for name in members]


def render_header(layout):
    table = layout["partition_table"]
    bootloader = layout["bootloader"]
    lines = [
        "/* Generated from the product flash layout. Do not edit. */",
        "#ifndef FLASH_LAYOUT_H__",
        "#define FLASH_LAYOUT_H__",
        "",
        "#define FLASH_LAYOUT_TABLE_MAGIC              0x%08XU" % TABLE_MAGIC,
        "#define FLASH_LAYOUT_TABLE_VERSION            %dU" % TABLE_VERSION,
        "#define FLASH_LAYOUT_TABLE_HEADER_SIZE        %dU" % TABLE_HEADER_SIZE,
        "#define FLASH_LAYOUT_TABLE_ENTRY_SIZE         %dU" % TABLE_ENTRY_SIZE,
        "#define FLASH_LAYOUT_TABLE_MAX_ENTRIES        %dU" % TABLE_MAX_ENTRIES,
        "#define FLASH_LAYOUT_TABLE_CRC_OFFSET         24U",
        "#define FLASH_LAYOUT_FLASH_DEVICE             \"%s\"" % layout["flash"]["device"],
        "#define FLASH_LAYOUT_FLASH_SIZE               %dU" % layout["flash"]["size"],
        "#define FLASH_LAYOUT_ERASE_SIZE               %dU" % layout["flash"]["erase_size"],
        "#define FLASH_LAYOUT_TABLE_PARTITION          \"%s\"" % table["name"],
        "#define FLASH_LAYOUT_TABLE_OFFSET             0x%08XU" % table["offset"],
        "#define FLASH_LAYOUT_TABLE_SIZE               %dU" % table["size"],
        "#define FLASH_LAYOUT_TABLE_COPY_SIZE          %dU" % table["copy_size"],
        "#define FLASH_LAYOUT_TABLE_COPY_COUNT         %dU" % table["copies"],
        "#define FLASH_LAYOUT_BOOTLOADER_SIZE          %dU" % bootloader["size"],
        "#define FLASH_LAYOUT_FLAG_FLASHABLE           0x%04XU" % FLAG_FLASHABLE,
        "#define FLASH_LAYOUT_FLAG_PRESERVE            0x%04XU" % FLAG_PRESERVE,
        "#define FLASH_LAYOUT_FLAG_BOOTABLE            0x%04XU" % FLAG_BOOTABLE,
        "#define FLASH_LAYOUT_TYPE_BOOTLOADER          %dU" % TYPE_IDS["bootloader"],
        "#define FLASH_LAYOUT_TYPE_METADATA            %dU" % TYPE_IDS["metadata"],
        "#define FLASH_LAYOUT_TYPE_APP                 %dU" % TYPE_IDS["app"],
        "#define FLASH_LAYOUT_TYPE_DATA                %dU" % TYPE_IDS["data"],
    ]
    for name, subtype_id in sorted(
            layout["subtype_ids"].items(), key=lambda item: item[1]):
        macro = "FLASH_LAYOUT_SUBTYPE_" + name.upper()
        lines.append("#define %-48s %dU" % (macro, subtype_id))
    lines.extend([
        "",
        "#endif /* FLASH_LAYOUT_H__ */",
        "",
    ])
    return "\n".join(lines)


def render_partitions_header(layout):
    lines = [
        "/* Generated from the product flash layout. Do not edit. */",
        "#ifndef FLASH_PARTITIONS_H__",
        "#define FLASH_PARTITIONS_H__",
        "",
        "#define FLASH_LAYOUT_PARTITION_COUNT          %dU" % len(layout["partitions"]),
        "#define FLASH_LAYOUT_PARTITIONS(X) \\",
    ]
    for index, partition in enumerate(layout["partitions"]):
        continuation = " \\" if index + 1 < len(layout["partitions"]) else ""
        lines.append(
            "    X(\"%s\", \"%s\", 0x%08XU, %dU)%s"
            % (partition["name"], layout["flash"]["device"],
               partition["offset"], partition["size"], continuation)
        )
    lines.extend(["", "#endif /* FLASH_PARTITIONS_H__ */", ""])
    return "\n".join(lines)


def render_partition_table(layout):
    entries = []
    for partition in layout["partitions"]:
        name = partition["name"].encode("ascii")
        name = name + b"\0" * (16 - len(name))
        entries.append(struct.pack(
            "<16sBBHIII16s",
            name,
            partition["type_id"],
            partition["subtype_id"],
            partition["flags"],
            partition["offset"],
            partition["size"],
            partition["load_address"],
            b"\0" * 16,
        ))
    entries = b"".join(entries)
    table_size = TABLE_HEADER_SIZE + len(entries)
    copy_size = layout["partition_table"]["copy_size"]
    copies = []
    for copy in range(TABLE_COPY_COUNT):
        priority = TABLE_PRIORITY_BASE + copy
        header = struct.pack(
            "<IHHIHHIIII",
            TABLE_MAGIC,
            TABLE_VERSION,
            TABLE_HEADER_SIZE,
            priority,
            len(layout["partitions"]),
            TABLE_ENTRY_SIZE,
            layout["flash"]["size"],
            table_size,
            0,
            0,
        )
        crc = zlib.crc32(header + entries) & 0xFFFFFFFF
        header = struct.pack(
            "<IHHIHHIIII",
            TABLE_MAGIC,
            TABLE_VERSION,
            TABLE_HEADER_SIZE,
            priority,
            len(layout["partitions"]),
            TABLE_ENTRY_SIZE,
            layout["flash"]["size"],
            table_size,
            crc,
            0,
        )
        table_copy = header + entries
        table_copy += b"\xFF" * (copy_size - len(table_copy))
        copies.append(table_copy)
    return b"".join(copies)
