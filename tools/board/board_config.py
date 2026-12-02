# Copyright (c) 2026 Evlers
# SPDX-License-Identifier: MIT

"""Validate a board description and generate compile-time configuration."""

import json
import os


# The format is still under active development. Keep version 1 until a stable
# published schema needs an explicitly incompatible successor.
BOARD_SCHEMA_VERSION = 1
MAX_SUPPORTED_DRAM_SIZE = 64 * 1024 * 1024

ROOT_KEYS = {
    "schema_version", "name", "clock", "dram", "console", "boot_flash",
}
CLOCK_KEYS = {"oscillator_hz", "cpu_hz", "video_pll_hz"}
DRAM_KEYS = {
    "base", "clock_hz", "access_mode", "chip_selects",
    "ddr8_remap", "type", "bus_width", "column_width", "row_width",
    "banks", "cas",
}
CONSOLE_KEYS = {
    "instance", "input_clock_hz", "baud_rate", "tx_pin", "rx_pin",
}
BOOT_FLASH_KEYS = {
    "instance", "chip_select", "mode", "input_clock_hz", "frequency_hz",
    "clock_pin", "chip_select_pin", "mosi_pin", "miso_pin",
}
PIN_KEYS = {"port", "pin", "function", "pull", "drive"}

DRAM_TYPES = {
    "sdr": 0,
    "ddr": 1,
    "mddr": 2,
}
GPIO_PORTS = {
    "A": 0,
    "B": 1,
    "C": 2,
    "D": 3,
    "E": 4,
    "F": 5,
}
GPIO_PULLS = {
    "none": 0,
    "up": 1,
    "down": 2,
}
GPIO_FUNCTION_MACROS = {
    0: "HAL_GPIO_INPUT",
    1: "HAL_GPIO_OUTPUT",
    2: "HAL_GPIO_FUNCTION_2",
    3: "HAL_GPIO_FUNCTION_3",
    4: "HAL_GPIO_FUNCTION_4",
    5: "HAL_GPIO_FUNCTION_5",
    6: "HAL_GPIO_FUNCTION_6",
    7: "HAL_GPIO_DISABLED",
}


def _object(value, label):
    if not isinstance(value, dict):
        raise ValueError("%s must be a JSON object" % label)
    return value


def _check_keys(value, allowed, label):
    unknown = set(value) - allowed
    missing = allowed - set(value)
    if unknown:
        raise ValueError(
            "%s contains unknown fields: %s" %
            (label, ", ".join(sorted(unknown))))
    if missing:
        raise ValueError(
            "%s is missing required fields: %s" %
            (label, ", ".join(sorted(missing))))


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


def _integer(value, label, minimum, maximum):
    if (isinstance(value, bool) or not isinstance(value, int) or
            value < minimum or value > maximum):
        raise ValueError(
            "%s must be an integer in %d..%d" %
            (label, minimum, maximum))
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


def _pin(value, label):
    value = _object(value, label)
    _check_keys(value, PIN_KEYS, label)
    port_name = _string(value["port"], label + ".port", 1).upper()
    if port_name not in GPIO_PORTS:
        raise ValueError("%s.port must be one of A..F" % label)
    pull_name = _string(value["pull"], label + ".pull").lower()
    if pull_name not in GPIO_PULLS:
        raise ValueError("%s.pull must be none, up, or down" % label)
    return {
        "port": port_name,
        "port_id": GPIO_PORTS[port_name],
        "pin": _integer(value["pin"], label + ".pin", 0, 31),
        "function": _integer(
            value["function"], label + ".function", 0, 7),
        "pull": pull_name,
        "pull_id": GPIO_PULLS[pull_name],
        "drive": _integer(value["drive"], label + ".drive", 0, 3),
    }


def _load_clock(document):
    clock = _object(document.get("clock"), "clock")
    _check_keys(clock, CLOCK_KEYS, "clock")
    return {
        "oscillator_hz": _integer(
            clock["oscillator_hz"], "clock.oscillator_hz", 1000000,
            100000000),
        "cpu_hz": _integer(
            clock["cpu_hz"], "clock.cpu_hz", 24000000, 720000000),
        "video_pll_hz": _integer(
            clock["video_pll_hz"], "clock.video_pll_hz", 30000000,
            600000000),
    }


def _load_dram(document):
    dram = _object(document.get("dram"), "dram")
    _check_keys(dram, DRAM_KEYS, "dram")
    dram_type = _string(dram["type"], "dram.type").lower()
    if dram_type not in DRAM_TYPES:
        raise ValueError("dram.type must be sdr, ddr, or mddr")
    base = _address(dram["base"], "dram.base")
    if base > 0x100000000 - MAX_SUPPORTED_DRAM_SIZE:
        raise ValueError("dram address range exceeds 32-bit address space")
    result = {
        "base": base,
        "clock_hz": _integer(
            dram["clock_hz"], "dram.clock_hz", 96000000, 200000000),
        "access_mode": _integer(
            dram["access_mode"], "dram.access_mode", 0, 1),
        "chip_selects": _integer(
            dram["chip_selects"], "dram.chip_selects", 1, 2),
        "ddr8_remap": _integer(
            dram["ddr8_remap"], "dram.ddr8_remap", 0, 1),
        "type": dram_type,
        "type_id": DRAM_TYPES[dram_type],
        "bus_width": _integer(
            dram["bus_width"], "dram.bus_width", 8, 32),
        "column_width": _integer(
            dram["column_width"], "dram.column_width", 8, 12),
        "row_width": _integer(
            dram["row_width"], "dram.row_width", 11, 16),
        "banks": _integer(dram["banks"], "dram.banks", 2, 8),
        "cas": _integer(dram["cas"], "dram.cas", 2, 3),
    }
    if result["bus_width"] not in (8, 16, 32):
        raise ValueError("dram.bus_width must be 8, 16, or 32")
    if result["banks"] not in (4, 8):
        raise ValueError("dram.banks must be 4 or 8")
    return result


def _load_console(document):
    console = _object(document.get("console"), "console")
    _check_keys(console, CONSOLE_KEYS, "console")
    result = {
        "instance": _integer(
            console["instance"], "console.instance", 0, 2),
        "input_clock_hz": _integer(
            console["input_clock_hz"], "console.input_clock_hz", 1000000,
            200000000),
        "baud_rate": _integer(
            console["baud_rate"], "console.baud_rate", 1200, 3000000),
        "tx_pin": _pin(console["tx_pin"], "console.tx_pin"),
        "rx_pin": _pin(console["rx_pin"], "console.rx_pin"),
    }
    if result["input_clock_hz"] < result["baud_rate"] * 16:
        raise ValueError(
            "console.input_clock_hz must be at least 16 times baud_rate")
    return result


def _load_boot_flash(document):
    flash = _object(document.get("boot_flash"), "boot_flash")
    _check_keys(flash, BOOT_FLASH_KEYS, "boot_flash")
    result = {
        "instance": _integer(
            flash["instance"], "boot_flash.instance", 0, 1),
        "chip_select": _integer(
            flash["chip_select"], "boot_flash.chip_select", 0, 3),
        "mode": _integer(flash["mode"], "boot_flash.mode", 0, 3),
        "input_clock_hz": _integer(
            flash["input_clock_hz"], "boot_flash.input_clock_hz", 24000000,
            400000000),
        "frequency_hz": _integer(
            flash["frequency_hz"], "boot_flash.frequency_hz", 100000,
            100000000),
        "clock_pin": _pin(flash["clock_pin"], "boot_flash.clock_pin"),
        "chip_select_pin": _pin(
            flash["chip_select_pin"], "boot_flash.chip_select_pin"),
        "mosi_pin": _pin(flash["mosi_pin"], "boot_flash.mosi_pin"),
        "miso_pin": _pin(flash["miso_pin"], "boot_flash.miso_pin"),
    }
    if result["frequency_hz"] > result["input_clock_hz"]:
        raise ValueError(
            "boot_flash.frequency_hz cannot exceed input_clock_hz")
    return result


def _validate_pin_conflicts(board):
    pins = [
        ("console.tx_pin", board["console"]["tx_pin"]),
        ("console.rx_pin", board["console"]["rx_pin"]),
        ("boot_flash.clock_pin", board["boot_flash"]["clock_pin"]),
        ("boot_flash.chip_select_pin",
         board["boot_flash"]["chip_select_pin"]),
        ("boot_flash.mosi_pin", board["boot_flash"]["mosi_pin"]),
        ("boot_flash.miso_pin", board["boot_flash"]["miso_pin"]),
    ]
    used = {}
    for label, pin in pins:
        key = (pin["port"], pin["pin"])
        if key in used:
            raise ValueError(
                "%s conflicts with %s on P%s%d" %
                (label, used[key], key[0], key[1]))
        used[key] = label


def load_board_config(path):
    path = os.path.abspath(path)
    try:
        with open(path, "r", encoding="utf-8") as source:
            document = json.load(source)
    except (OSError, ValueError) as error:
        raise ValueError("cannot read board configuration %s: %s" %
                         (path, error))

    document = _object(document, "board configuration")
    _check_keys(document, ROOT_KEYS, "board configuration")
    if document.get("schema_version") != BOARD_SCHEMA_VERSION:
        raise ValueError(
            "unsupported board schema_version %r (expected %d)" %
            (document.get("schema_version"), BOARD_SCHEMA_VERSION))
    board = {
        "path": path,
        "name": _string(document.get("name"), "name", 63),
        "clock": _load_clock(document),
        "dram": _load_dram(document),
        "console": _load_console(document),
        "boot_flash": _load_boot_flash(document),
    }
    _validate_pin_conflicts(board)
    return board


def _macro_pin(lines, prefix, pin):
    lines.extend([
        "#define %-44s HAL_GPIO_PORT_%s" %
        (prefix + "_PORT", pin["port"]),
        "#define %-44s %dU" % (prefix + "_PIN", pin["pin"]),
        "#define %-44s %s" %
        (prefix + "_FUNCTION", GPIO_FUNCTION_MACROS[pin["function"]]),
        "#define %-44s HAL_GPIO_PULL_%s" %
        (prefix + "_PULL", pin["pull"].upper()),
        "#define %-44s %dU" % (prefix + "_DRIVE", pin["drive"]),
    ])


def render_header(board):
    clock = board["clock"]
    dram = board["dram"]
    console = board["console"]
    flash = board["boot_flash"]
    lines = [
        "/* Generated from the board configuration. Do not edit. */",
        "#ifndef BOOT_BOARD_CONFIG_H__",
        "#define BOOT_BOARD_CONFIG_H__",
        "",
        "#define BOOT_BOARD_NAME                         \"%s\"" %
        board["name"],
        "#define BOOT_BOARD_OSCILLATOR_HZ                %dU" %
        clock["oscillator_hz"],
        "#define BOOT_BOARD_CPU_HZ                       %dU" %
        clock["cpu_hz"],
        "#define BOOT_BOARD_VIDEO_PLL_HZ                 %dU" %
        clock["video_pll_hz"],
        "#define BOOT_BOARD_DRAM_BASE                    0x%08XU" %
        dram["base"],
        "#define BOOT_BOARD_DRAM_CLOCK_HZ                %dU" %
        dram["clock_hz"],
        "#define BOOT_BOARD_DRAM_ACCESS_MODE             %dU" %
        dram["access_mode"],
        "#define BOOT_BOARD_DRAM_CHIP_SELECTS            %dU" %
        dram["chip_selects"],
        "#define BOOT_BOARD_DRAM_DDR8_REMAP              %dU" %
        dram["ddr8_remap"],
        "#define BOOT_BOARD_DRAM_TYPE                    %dU" %
        dram["type_id"],
        "#define BOOT_BOARD_DRAM_BUS_WIDTH               %dU" %
        dram["bus_width"],
        "#define BOOT_BOARD_DRAM_COLUMN_WIDTH            %dU" %
        dram["column_width"],
        "#define BOOT_BOARD_DRAM_ROW_WIDTH               %dU" %
        dram["row_width"],
        "#define BOOT_BOARD_DRAM_BANKS                   %dU" %
        dram["banks"],
        "#define BOOT_BOARD_DRAM_CAS                     %dU" % dram["cas"],
        "#define BOOT_BOARD_CONSOLE_INSTANCE             %dU" %
        console["instance"],
        "#define BOOT_BOARD_CONSOLE_INPUT_CLOCK_HZ       %dU" %
        console["input_clock_hz"],
        "#define BOOT_BOARD_CONSOLE_BAUD_RATE            %dU" %
        console["baud_rate"],
    ]
    _macro_pin(lines, "BOOT_BOARD_CONSOLE_TX", console["tx_pin"])
    _macro_pin(lines, "BOOT_BOARD_CONSOLE_RX", console["rx_pin"])
    lines.extend([
        "#define BOOT_BOARD_FLASH_SPI_INSTANCE           %dU" %
        flash["instance"],
        "#define BOOT_BOARD_FLASH_SPI_CHIP_SELECT        %dU" %
        flash["chip_select"],
        "#define BOOT_BOARD_FLASH_SPI_MODE               %dU" % flash["mode"],
        "#define BOOT_BOARD_FLASH_SPI_INPUT_CLOCK_HZ     %dU" %
        flash["input_clock_hz"],
        "#define BOOT_BOARD_FLASH_SPI_FREQUENCY_HZ       %dU" %
        flash["frequency_hz"],
    ])
    _macro_pin(lines, "BOOT_BOARD_FLASH_SPI_CLOCK", flash["clock_pin"])
    _macro_pin(lines, "BOOT_BOARD_FLASH_SPI_CS", flash["chip_select_pin"])
    _macro_pin(lines, "BOOT_BOARD_FLASH_SPI_MOSI", flash["mosi_pin"])
    _macro_pin(lines, "BOOT_BOARD_FLASH_SPI_MISO", flash["miso_pin"])
    lines.extend(["", "#endif /* BOOT_BOARD_CONFIG_H__ */", ""])
    return "\n".join(lines)
