#!/usr/bin/env python3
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
        # session so a parent project can never receive the generated file.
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
                generated_dir=None):
    if command not in COMMANDS:
        raise KconfigError("unsupported Kconfig command: %s" % command)

    prefer_config = command != "defconfig"
    kconf, paths = load_configuration(
        root, config_path=config_path, defconfig_path=defconfig_path,
        generated_dir=generated_dir, prefer_config=prefer_config)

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
