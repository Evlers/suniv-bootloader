#!/usr/bin/env python3
# Copyright (c) 2026 Evlers
# SPDX-License-Identifier: MIT

"""Generate the bootloader configuration with Kconfiglib."""

import argparse
import os
import sys


COMMANDS = ("defconfig", "olddefconfig", "menuconfig", "savedefconfig")


class KconfigError(RuntimeError):
    pass


def require_kconfiglib():
    try:
        import kconfiglib
    except ImportError as error:
        raise KconfigError(
            "kconfiglib is required; install it with: python -m pip install "
            "-r tools/kconfig/requirements.txt"
        ) from error
    return kconfiglib


def default_paths(root, generated_dir=None):
    root = os.path.abspath(root)
    if generated_dir is None:
        generated_dir = os.path.join(root, "build", "generated")
    else:
        generated_dir = os.path.abspath(generated_dir)
    return {
        "root": root,
        "kconfig": os.path.join(root, "Kconfig"),
        "config": os.path.join(root, ".config"),
        "defconfig": os.path.join(root, "defconfig"),
        "generated_dir": generated_dir,
        "header": os.path.join(generated_dir, "autoconf.h"),
    }


def load_configuration(root, config_path=None, defconfig_path=None,
                       generated_dir=None, prefer_config=True):
    kconfiglib = require_kconfiglib()
    paths = default_paths(root, generated_dir=generated_dir)
    if config_path:
        paths["config"] = os.path.abspath(config_path)
    if defconfig_path:
        paths["defconfig"] = os.path.abspath(defconfig_path)

    environment = {
        name: os.environ.get(name) for name in ("srctree", "KCONFIG_CONFIG")
    }
    try:
        os.environ["srctree"] = paths["root"]
        os.environ["KCONFIG_CONFIG"] = paths["config"]
        kconf = kconfiglib.Kconfig(paths["kconfig"], warn=True)
    finally:
        for name, value in environment.items():
            if value is None:
                os.environ.pop(name, None)
            else:
                os.environ[name] = value

    seed = None
    if prefer_config and os.path.isfile(paths["config"]):
        seed = paths["config"]
    elif os.path.isfile(paths["defconfig"]):
        seed = paths["defconfig"]
    if seed:
        kconf.load_config(seed)
    return kconf, paths


def save_outputs(kconf, paths):
    os.makedirs(paths["generated_dir"], exist_ok=True)
    kconf.write_config(paths["config"])
    kconf.write_autoconf(paths["header"])


def symbol(kconf, name):
    result = kconf.syms.get(name)
    if result is None:
        raise KconfigError("%s is not defined" % name)
    return result


def config_int(kconf, name):
    return int(symbol(kconf, name).str_value, 0)


def resolve_path(path, roots):
    """Resolve a relative path against the profile directory, then fallback roots.

    The defconfig directory is the profile root: a profile can keep its
    board.json and Logo next to the defconfig and move as a unit. Fall back to
    the additional roots for callers that build from a separate output tree.
    """
    path = path.strip()
    if not path:
        raise ValueError("path cannot be empty")
    if os.path.isabs(path):
        return os.path.normpath(path)

    unique_roots = []
    for root in roots:
        root = os.path.abspath(root)
        if root not in unique_roots:
            unique_roots.append(root)
    for root in unique_roots:
        candidate = os.path.normpath(os.path.join(root, path))
        if os.path.exists(candidate):
            return candidate
    return os.path.normpath(os.path.join(unique_roots[0], path))


def config_path(kconf, name, roots):
    path = symbol(kconf, name).str_value.strip()
    if not path:
        raise KconfigError("%s cannot be empty" % name)
    return resolve_path(path, roots)


def logo_config(kconf, roots, partition_table):
    enabled = kconf.syms.get("BOOT_USING_LOGO")
    if enabled is None or enabled.tri_value != 2:
        return None

    source = symbol(kconf, "BOOT_LOGO_IMAGE_PATH").str_value.strip()
    if not source:
        raise KconfigError("BOOT_LOGO_IMAGE_PATH cannot be empty")
    source = resolve_path(source, roots)

    width = config_int(kconf, "BOOT_LOGO_IMAGE_WIDTH")
    height = config_int(kconf, "BOOT_LOGO_IMAGE_HEIGHT")
    lcd_width = config_int(kconf, "BOOT_LCD_WIDTH")
    lcd_height = config_int(kconf, "BOOT_LCD_HEIGHT")
    bit_depth = config_int(kconf, "BOOT_LCD_BIT_DEPTH")
    if width > lcd_width or height > lcd_height:
        raise KconfigError(
            "Boot Logo output %dx%d exceeds LCD %dx%d"
            % (width, height, lcd_width, lcd_height))

    config = {
        "source": os.path.normpath(source),
        "size": "%dx%d" % (width, height),
        "framebuffer_address": config_int(kconf, "BOOT_FRAMEBUFFER_ADDR"),
        "framebuffer_size": lcd_width * lcd_height * bit_depth // 8,
    }
    if not partition_table:
        config.update({
            "flash_offset": config_int(kconf, "BOOT_LOGO_FLASH_OFFSET"),
            "max_size": config_int(kconf, "BOOT_LOGO_MAX_SIZE"),
        })
    return config


def build_config(kconf, paths, image_root, launch_root=None):
    """Resolve Kconfig into the build inputs shared by SCons and CMake.

    The defconfig directory is the profile root. Relative board and Logo paths
    are resolved there first, then under the launch and image roots.
    """
    partition_table = kconf.syms.get("BOOT_USING_PARTITION_TABLE")
    partition_table = (
        partition_table is not None and partition_table.tri_value == 2)
    roots = [os.path.dirname(paths["defconfig"])]
    if launch_root:
        roots.append(launch_root)
    roots.append(image_root)
    config = {
        "header": paths["header"],
        "board_config_path": config_path(
            kconf, "BOOT_BOARD_CONFIG_PATH", roots),
        "logo": logo_config(kconf, roots, partition_table),
        "partition_table": partition_table,
    }
    if not partition_table:
        config["application"] = {
            "offset": config_int(kconf, "BOOT_APPLICATION_OFFSET"),
            "size": config_int(kconf, "BOOT_APPLICATION_MAX_SIZE"),
            "load_address": config_int(
                kconf, "BOOT_APPLICATION_LOAD_ADDRESS"),
        }
    else:
        config["application"] = None
    return config


def _run_menuconfig(kconf, paths):
    try:
        import menuconfig
    except ImportError as error:
        raise KconfigError(
            "the Kconfiglib menuconfig frontend is unavailable; install "
            "tools/kconfig/requirements.txt"
        ) from error

    environment = {
        name: os.environ.get(name) for name in ("srctree", "KCONFIG_CONFIG")
    }
    try:
        # The frontend resolves its save path from KCONFIG_CONFIG when the UI
        # starts. Keep the explicit Bootloader paths active for the complete
        # session so a surrounding build cannot redirect the generated file.
        os.environ["srctree"] = paths["root"]
        os.environ["KCONFIG_CONFIG"] = paths["config"]
        menuconfig.menuconfig(kconf)
    finally:
        for name, value in environment.items():
            if value is None:
                os.environ.pop(name, None)
            else:
                os.environ[name] = value


def run_command(command, root, config_path=None, defconfig_path=None,
                generated_dir=None, overrides=None):
    if command not in COMMANDS:
        raise KconfigError("unsupported Kconfig command: %s" % command)

    prefer_config = command != "defconfig"
    kconf, paths = load_configuration(
        root, config_path=config_path, defconfig_path=defconfig_path,
        generated_dir=generated_dir, prefer_config=prefer_config)

    if overrides:
        for name, value in overrides.items():
            symbol(kconf, name).set_value(value)

    if command == "menuconfig":
        _run_menuconfig(kconf, paths)
    elif command == "savedefconfig":
        if not os.path.isfile(paths["config"]):
            raise KconfigError("cannot save defconfig before .config exists")
        kconf.write_min_config(paths["defconfig"])

    save_outputs(kconf, paths)
    return kconf, paths


def _default_root():
    return os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))


def main():
    parser = argparse.ArgumentParser(
        description="Configure the standalone F1C100s/F1C200s bootloader")
    parser.add_argument("command", choices=COMMANDS)
    parser.add_argument("--root", default=_default_root())
    parser.add_argument("--config")
    parser.add_argument("--defconfig")
    parser.add_argument("--generated-dir")
    args = parser.parse_args()

    try:
        _, paths = run_command(args.command, args.root,
                               config_path=args.config,
                               defconfig_path=args.defconfig,
                               generated_dir=args.generated_dir)
    except (KconfigError, OSError) as error:
        print("error: %s" % error, file=sys.stderr)
        return 1

    print("Kconfig %s: %s" % (args.command, paths["config"]))
    print("Generated: %s" % paths["header"])
    return 0


if __name__ == "__main__":
    sys.exit(main())
