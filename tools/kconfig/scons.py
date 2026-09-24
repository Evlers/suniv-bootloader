"""Kconfig support for standalone and parent-project SCons builds."""

import os

from SCons.Script import AddOption, Exit, GetOption

from kconfig.kconfig import run_command


COMMANDS = ("defconfig", "olddefconfig", "menuconfig", "savedefconfig")


def _symbol(kconf, name):
    symbol = kconf.syms.get(name)
    if symbol is None:
        raise RuntimeError("%s is not defined" % name)
    return symbol


def _config_int(kconf, name):
    return int(_symbol(kconf, name).str_value, 0)


def _config_path(kconf, name, root):
    path = _symbol(kconf, name).str_value.strip()
    if not path:
        raise RuntimeError("%s cannot be empty" % name)
    if not os.path.isabs(path):
        path = os.path.join(root, path)
    return os.path.normpath(path)


def _logo_config(kconf, image_root, partition_table):
    enabled = kconf.syms.get("BOOT_USING_LOGO")
    if enabled is None or enabled.tri_value != 2:
        return None
    source = _symbol(kconf, "BOOT_LOGO_IMAGE_PATH").str_value.strip()
    if not source:
        raise RuntimeError("BOOT_LOGO_IMAGE_PATH cannot be empty")
    if not os.path.isabs(source):
        source = os.path.join(image_root, source)

    width = _config_int(kconf, "BOOT_LOGO_IMAGE_WIDTH")
    height = _config_int(kconf, "BOOT_LOGO_IMAGE_HEIGHT")
    lcd_width = _config_int(kconf, "BOOT_LCD_WIDTH")
    lcd_height = _config_int(kconf, "BOOT_LCD_HEIGHT")
    bit_depth = _config_int(kconf, "BOOT_LCD_BIT_DEPTH")
    if width > lcd_width or height > lcd_height:
        raise RuntimeError(
            "Boot Logo output %dx%d exceeds LCD %dx%d"
            % (width, height, lcd_width, lcd_height)
        )

    config = {
        "source": os.path.normpath(source),
        "size": "%dx%d" % (width, height),
        "framebuffer_address": _config_int(kconf, "BOOT_FRAMEBUFFER_ADDR"),
        "framebuffer_size": lcd_width * lcd_height * bit_depth // 8,
    }
    if not partition_table:
        config.update({
            "flash_offset": _config_int(kconf, "BOOT_LOGO_FLASH_OFFSET"),
            "max_size": _config_int(kconf, "BOOT_LOGO_MAX_SIZE"),
        })
    return config


def _build_config(kconf, paths, image_root):
    partition_table = kconf.syms.get("BOOT_USING_PARTITION_TABLE")
    partition_table = (
        partition_table is not None and partition_table.tri_value == 2)
    config = {
        "header": paths["header"],
        "board_config_path": _config_path(
            kconf, "BOOT_BOARD_CONFIG_PATH", image_root),
        "logo": _logo_config(kconf, image_root, partition_table),
        "partition_table": partition_table,
    }
    if not partition_table:
        config["application"] = {
            "offset": _config_int(kconf, "BOOT_APPLICATION_OFFSET"),
            "size": _config_int(kconf, "BOOT_APPLICATION_MAX_SIZE"),
            "load_address": _config_int(
                kconf, "BOOT_APPLICATION_LOAD_ADDRESS"),
        }
    else:
        config["application"] = None
    return config


def _register_options(external):
    option_prefix = "bootloader-" if external else ""
    destination_prefix = "external_boot_" if external else "boot_"

    for command in COMMANDS:
        AddOption(
            "--" + option_prefix + command,
            dest=destination_prefix + command,
            action="store_true",
            default=False,
            help="run Bootloader Kconfig %s" % command,
        )

    selected = [
        command for command in COMMANDS
        if GetOption(destination_prefix + command)
    ]
    if len(selected) > 1:
        raise ValueError("Select only one Bootloader Kconfig command.")
    return selected[0] if selected else None


def configure_bootloader(root, external_defconfig=None, output_root=None):
    """Configure a Bootloader build and process its SCons config command.

    With no external defconfig, the standalone commands are --defconfig,
    --olddefconfig, --menuconfig, and --savedefconfig. A parent project passes
    its defconfig path and receives the corresponding --bootloader-* commands.
    """
    root = os.path.abspath(root)
    external = external_defconfig is not None
    if external:
        if output_root is None:
            raise RuntimeError("external Bootloader build requires an output root")
        config_root = os.path.join(os.path.abspath(output_root), "bootloader")
        config_path = os.path.join(config_root, ".config")
        generated_dir = os.path.join(config_root, "generated")
    else:
        config_path = os.path.join(root, ".config")
        generated_dir = os.path.join(root, "build", "generated")
    defconfig_path = (
        os.path.abspath(external_defconfig)
        if external else os.path.join(root, "defconfig")
    )

    try:
        command = _register_options(external)
        if not os.path.isfile(defconfig_path):
            raise RuntimeError(
                "Bootloader defconfig does not exist: %s" % defconfig_path
            )

        arguments = {
            "config_path": config_path,
            "defconfig_path": defconfig_path,
            "generated_dir": generated_dir,
        }
        if command == "menuconfig" and external:
            run_command("defconfig", root, **arguments)
            run_command("menuconfig", root, **arguments)
            run_command("savedefconfig", root, **arguments)
            result = None
        elif command:
            result = run_command(command, root, **arguments)
        else:
            default_command = "defconfig" if external else "olddefconfig"
            result = run_command(default_command, root, **arguments)
    except (OSError, RuntimeError, ValueError) as error:
        print("Invalid Bootloader configuration: %s" % error)
        Exit(1)

    if command:
        Exit(0)
    return result


def load_build_config(root, external_defconfig=None, output_root=None,
                      image_root=None):
    """Run Bootloader Kconfig integration and return SCons build inputs."""
    root = os.path.abspath(root)
    image_root = os.path.abspath(image_root or root)
    kconf, paths = configure_bootloader(
        root, external_defconfig, output_root=output_root)
    try:
        return _build_config(kconf, paths, image_root)
    except (KeyError, OSError, RuntimeError, TypeError, ValueError) as error:
        print("Invalid Bootloader build configuration: %s" % error)
        Exit(1)
