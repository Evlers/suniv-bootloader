#!/usr/bin/env python3
# Copyright (c) 2026 Evlers
# SPDX-License-Identifier: MIT

"""Kconfig and board support for the CMake build.

CMake is an additional build system for the Bootloader. The SCons build stays
supported, and both build systems share this Kconfig/defconfig contract. The
defconfig directory is the profile root; relative board and Logo paths resolve
there first, then from the project root.
"""

import argparse
import os
import sys

_SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
_TOOLS_ROOT = os.path.dirname(_SCRIPT_DIR)

# Running this file as a script puts its own directory first on sys.path,
# where kconfig.py would shadow the kconfig package. Import through the tools
# root so script execution and "import kconfig.cmake" resolve identically.
for _entry in list(sys.path):
    if os.path.abspath(_entry or os.getcwd()) == _SCRIPT_DIR:
        sys.path.remove(_entry)
if _TOOLS_ROOT not in sys.path:
    sys.path.insert(0, _TOOLS_ROOT)

from board.board_config import load_board_config, render_header
from board.validation import validate_build_config
from kconfig.kconfig import KconfigError, build_config, run_command


COMMANDS = ("defconfig", "olddefconfig", "menuconfig", "savedefconfig")


def configure_bootloader(root, command=None, defconfig_path=None,
                         config_path=None, generated_dir=None,
                         board_override=None):
    """Configure a Bootloader build and process its Kconfig command.

    The commands match the SCons integration: defconfig, olddefconfig,
    menuconfig, and savedefconfig. olddefconfig is the default so local
    changes in the generated .config survive a CMake reconfigure.
    """
    root = os.path.abspath(root)
    if command is None:
        command = "olddefconfig"
    if defconfig_path is None:
        defconfig_path = os.path.join(root, "defconfig")
    defconfig_path = os.path.abspath(defconfig_path)
    if generated_dir is None:
        generated_dir = os.path.join(root, "build", "generated")
    generated_dir = os.path.abspath(generated_dir)
    if config_path is None:
        config_path = os.path.join(generated_dir, ".config")
    config_path = os.path.abspath(config_path)

    if not os.path.isfile(defconfig_path):
        raise KconfigError(
            "Bootloader defconfig does not exist: %s" % defconfig_path)

    overrides = None
    if board_override is not None:
        overrides = {"BOOT_BOARD_CONFIG_PATH": board_override}
    return run_command(
        command, root, config_path=config_path,
        defconfig_path=defconfig_path, generated_dir=generated_dir,
        overrides=overrides)


def load_build_config(root, command=None, defconfig_path=None,
                      config_path=None, generated_dir=None,
                      board_override=None, image_root=None,
                      launch_root=None):
    """Run Bootloader Kconfig integration and return CMake build inputs."""
    root = os.path.abspath(root)
    image_root = os.path.abspath(image_root or root)
    kconf, paths = configure_bootloader(
        root, command=command, defconfig_path=defconfig_path,
        config_path=config_path, generated_dir=generated_dir,
        board_override=board_override)
    return build_config(
        kconf, paths, image_root, launch_root=launch_root)


def write_board_header(board, output):
    os.makedirs(os.path.dirname(output), exist_ok=True)
    with open(output, "w", encoding="utf-8") as header:
        header.write(render_header(board))


def _default_root():
    return os.path.abspath(os.path.join(_SCRIPT_DIR, "..", ".."))


def main():
    parser = argparse.ArgumentParser(
        description="Configure the F1C100s/F1C200s bootloader for CMake")
    parser.add_argument("command", nargs="?", choices=COMMANDS,
                        default="olddefconfig",
                        help="Kconfig command (default: olddefconfig)")
    parser.add_argument("--root", default=_default_root())
    parser.add_argument("--defconfig")
    parser.add_argument("--config")
    parser.add_argument("--generated-dir")
    parser.add_argument("--launch-dir")
    parser.add_argument(
        "--board-config",
        help="override BOOT_BOARD_CONFIG_PATH with this JSON file")
    args = parser.parse_args()

    root = os.path.abspath(args.root)
    generated_dir = os.path.abspath(
        args.generated_dir or os.path.join(root, "build", "generated"))
    defconfig_path = os.path.abspath(
        args.defconfig or os.path.join(root, "defconfig"))
    board_override = args.board_config
    if board_override and not os.path.isabs(board_override):
        board_override = os.path.join(root, board_override)
    if board_override:
        board_override = os.path.abspath(board_override)
    launch_root = (
        os.path.abspath(args.launch_dir) if args.launch_dir else None)

    try:
        config = load_build_config(
            root, command=args.command, defconfig_path=defconfig_path,
            config_path=args.config, generated_dir=generated_dir,
            board_override=board_override, launch_root=launch_root)
        board = load_board_config(config["board_config_path"])
        validate_build_config(board, config)
        board_header = os.path.join(generated_dir, "board_config.h")
        write_board_header(board, board_header)
    except (KconfigError, KeyError, OSError, RuntimeError, TypeError,
            ValueError) as error:
        print("error: %s" % error, file=sys.stderr)
        return 1

    print("Configured board: %s" % board["name"])
    print("Partition table: %s" % (
        "yes" if config["partition_table"] else "no"))
    print("Boot logo: %s" % ("yes" if config["logo"] else "no"))
    print("Generated: %s" % config["header"])
    print("Generated: %s" % board_header)
    return 0


if __name__ == "__main__":
    sys.exit(main())
