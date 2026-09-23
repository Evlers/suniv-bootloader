## Allwinner F1C100s Bootloader

[中文](README_CN.md) | English

### Overview

This is a minimalist bootloader for F1C100s/F1C200s, to boot a baremetal or rtos application(images)

### Build and Download
```shell
# Create or refresh the standalone configuration, then build with SCons
scons --defconfig
scons --menuconfig
scons -j24

# Using xfel to write the Bootloader to SPI NOR
tools\sunxi\xfel.exe spinor write 0x00000000 build\bootloader.bin

# Or Using xfel tools download to ddr and running
tools\sunxi\xfel.exe ddr
tools\sunxi\xfel.exe write 0x81F80000 build\bootloader.bin
tools\sunxi\xfel.exe exec 0x81F80000
```

The standalone feature configuration is defined by `Kconfig`. The tracked
`defconfig` seeds the local `.config`, and Kconfiglib generates
`build/generated/autoconf.h` for SCons. All source-level settings use
`CONFIG_*` macros; no RT-Thread `rtconfig.h` is used. Physical flash partitions
and the Application load address are intentionally separate from Kconfig and
come from `flash_layout.json`. Its current `schema_version` is 1. Sizes are
decimal byte counts; offsets and addresses are hexadecimal strings. Only SCons is supported at
present; CMake integration is reserved for a later phase.

The supported SCons configuration commands are:

```shell
scons --defconfig
scons --olddefconfig
scons --menuconfig
scons --savedefconfig
```

Install the Python dependency with
`python -m pip install -r tools/kconfig/requirements.txt` when Kconfiglib is not
already available. `RTT_EXEC_PATH` may point to the GNU Arm toolchain;
`CROSS_COMPILE` may override the default `arm-none-eabi-` prefix.

The Bootloader build reads only its own `BOOT_*` feature settings. A parent
build supplies a product flash layout explicitly; the Bootloader never loads
or parses the parent's RT-Thread configuration. After the Bootloader displays
its logo, the Application initializes the display again during normal startup.

### Hardware abstraction

Bootloader hardware access is exposed through the `include/hal` interfaces.
Clock, DRAM, GPIO, UART, SPI, NOR flash, MMU, display, interrupt, cache, and
watchdog users no longer access registers directly. Board defaults live in
`src/board/hal-platform.c`, while SoC implementations live in `src/hal`;
peripheral initializers accept configuration
structures, so products can select instances, pins, rates, memory geometry,
and polling timeouts at runtime. Kconfig supplies the default product profile.

Only `hal_mmio.h` performs volatile memory-mapped I/O. The SUNIV HAL backends
use that boundary because bare-metal peripheral control ultimately requires
register transactions; application, service, image, panel, and board flow code
must not include it.

Some low-level SUNIV algorithms remain derived from xboot under its permissive
MIT license. Their copyright and license notices are intentionally retained in
the corresponding source files and in `THIRD_PARTY_NOTICES.md`. The project
license is in the repository-root `LICENSE` file; additional upstream license
texts are kept in `LICENSES/`. Renaming or refactoring does not remove those
obligations. The former GPL-tagged local UART implementation has been replaced
by a runtime-configurable MIT HAL; attribution is retained for the xboot
initialization sequence on which it is based.

A parent SCons project passes its product defconfig, flash layout, and output
directory when including the Bootloader. The returned value exposes the
validated layout and generated artifacts without requiring the parent to load
Kconfiglib:

```python
bootloader = SConscript(
    './bootloader/SConscript',
    variant_dir='build/bootloader',
    duplicate=False,
    exports={
        'BOOTLOADER_DEFCONFIG': os.path.abspath(
            'board/config/bootloader/defconfig'),
        'BOOTLOADER_FLASH_LAYOUT': os.path.abspath(
            'board/config/flash_layout.json'),
        'BOOTLOADER_OUTPUT_ROOT': os.path.abspath('build'),
    })
flash_layout = bootloader['flash_layout']
application = bootloader['application']
partition_table = bootloader['partition_table']
```

The included SConscript registers the prefixed `--bootloader-defconfig`,
`--bootloader-olddefconfig`, `--bootloader-menuconfig`, and
`--bootloader-savedefconfig` commands and owns all generated-file handling.
The parent does not import the Bootloader Kconfig Python implementation.
`flash_layout` contains validated basic Python values and no FEL commands.
Image paths name final artifacts relative to the top-level SCons project root,
so a parent can own product-specific outputs without changing this repository.
`application` supplies the bootable partition's
load address and size for the parent linker. The same build generates
`generated/flash_layout.h` plus a CRC-protected, redundant
`partition-table.bin`. The two independently checksummed copies have explicit
selection priorities. At runtime the Bootloader validates both copies and
obtains the Logo and bootable Application locations from the highest-priority
valid copy; only the partition-table bootstrap location is compiled in.

Partition subtypes are extensible without changing the 48-byte on-flash entry.
IDs 0 through 15 are standard values (`firmware`, `filesystem`,
`configuration`, `calibration`, `certificate`, `database`, `resource`,
`user_data`, `backup`, and `raw` cover common payloads); 16 through 127 are
reserved for future standard values. A product may declare lower-snake-case
names in the top-level `custom_subtypes` object with IDs from 128 through 255.
The generated header exports every standard and custom value as a
`FLASH_LAYOUT_SUBTYPE_*` macro. Host flashing is selected by partition name and
`flash_sets`, so subtype does not constrain the input file format.

### Boot Logo

`CONFIG_BOOT_USING_LOGO` enables the standalone Bootloader display path. The
driver accepts an RGB565 `BI_BITFIELDS` BMP that is no larger than the LCD or
the configured Logo partition. It does not scale images at runtime.

`LCD panel initialization driver` selects the panel-side startup method.
`Generic RGB panel` is the default: it skips all serial commands and configures
only the display controller, parallel RGB pins, framebuffer, and backlight.
Select `Sitronix ST7701S` to send the existing three-wire command sequence
through the board profile's CS/SCK/SDA pins. LCD timing and polarity remain
separate Kconfig settings for either selection.

`Parallel RGB GPIO data width` is independent from the RGB565 framebuffer
format. The default 16-bit option uses PD1-PD11 and PD13-PD21 and enables the
TCON RGB565 dither path. The optional 24-bit RGB888 route uses PD0-PD21 plus
PE0-PE5 and disables output dithering. Select 24-bit only on boards that route
all six additional PE signals; those pins are shared with other peripherals on
many F1C100s/F1C200s designs.

Set `CONFIG_BOOT_LOGO_IMAGE_PATH` to a Pillow-supported source image. Relative
paths are resolved from the top-level SCons project directory; for standalone
builds this is the Bootloader directory. During a normal SCons build,
`tools/image/convert_to_rgb565_bmp.py` automatically creates the Logo
partition's configured final image (standalone default: `build/bootlogo.bmp`)
using the decimal width and height configured by
`CONFIG_BOOT_LOGO_IMAGE_WIDTH` and `CONFIG_BOOT_LOGO_IMAGE_HEIGHT`. Their
defaults are 320x180, with `contain` and a black `#000000` background. The
supplied generic source is `assets/logo/allwinner_boot_logo.png`;
product-specific sources belong in the parent product repository.

The horizontal alignment can be Left, Center, or Right, and the vertical
alignment can be Top, Center, or Bottom. Both default to Center. Before reading
or validating the BMP, the driver fills the framebuffer with
`CONFIG_BOOT_LOGO_BACKGROUND_COLOR` (default RGB565 `0x0000`) and cleans the
D-cache. This prevents a warm reset from briefly scanning the previous frame.

The standalone `flash_layout.json` reserves `0x0000A000` through `0x0000BFFF`
for two partition-table copies and `0x0000C000` through `0x000FFFFF` for the
optional Logo. The Application starts at `0x00100000`. A manually provisioned
device must receive the table as well as the selected images:

```shell
tools\sunxi\xfel.exe spinor write 0x0000A000 build\partition-table.bin
tools\sunxi\xfel.exe spinor write 0x0000C000 build\bootlogo.bmp
```

See `tools/image/README.md` for conversion details.

### Startup Step
```
-> BootROM loads and runs the Bootloader at SRAM 0x00000000
    -> Save the FEL context and handle a retained FEL request
        -> Initialize clocks and DRAM while executing from SRAM
            -> Copy the loadable Bootloader image to DDR 0x81F80000
                -> Continue in DDR and initialize the stacks and BSS
                    -> Initialize the console, MMU, and SPI NOR
                        -> Validate and select a redundant flash partition table
                            -> Optionally load and display the Boot Logo
                                -> Locate, validate, and load the bootable Application
                                    -> Clean the data cache and invalidate the instruction cache
                                        -> Jump to the loaded Application
```

The current implementation treats only the lower 32 KiB SRAM window,
`0x00000000`-`0x00007fff`, as reliable. The linker reserves the final 32 bytes
(`0x7fe0`-`0x7fff`) for the Boot Mailbox and uses the remaining 32736 bytes for
the Bootloader's SRAM-linked sections and CPU-mode stacks. The link fails if
those sections exceed this region.

The loadable part of the Bootloader is copied to DDR `0x81F80000` and continues
executing there to speed up subsequent work. However, BootROM still loads the
initial image into SRAM, and data, BSS, and stacks remain constrained by the
32 KiB SRAM layout. The effective Bootloader size limit is therefore the SRAM
link region, not the 512 KiB of DDR after `0x81F80000` on an F1C100S.

### Application (Image) File Header
```
_start:
    b system_vectors            ; Jump to the system vectors table
    .long 0xaa55aa55            ; Special flag 0xaa55aa55
    .long 0                     ; Reserved 4 bytes
    .long image_size            ; Size of the image

    .global system_vectors      ; Declare system_vectors as a global symbol

system_vectors:
    b reset                     ; Jump to the reset handler
```
**In the definition of this image file header, `_start` is the entry point of the program and also the starting address of the file. The file header contains the following components:**
- Program Entry Point (_start): The instruction b system_vectors jumps to the system_vectors label, starting the program.
- 0xaa55aa55 Flag: After the entry point, there is a 4-byte flag value 0xaa55aa55. This special flag is used to mark the start of the image and helps the Bootloader verify the image’s validity.
- Reserved Space: Following the flag is 4 bytes of reserved space (set to 0). This space can be used for future expansion or other purposes.
- Image Size (image_size): The next field is the size of the image, represented by image_size. This value is typically read by the Bootloader to determine the image size, ensuring that the Bootloader can load the entire image correctly.
- Program Vectors (system_vectors): This is a global symbol pointing to the program’s reset vector. The instruction b reset jumps to the reset handler, usually for system initialization.

### Boot Mailbox and Return to FEL Mode

The Bootloader and application share a 32-byte `suniv_boot_mailbox` in the
`.boot_mailbox` section. Its ABI is fixed:

| Offset | Size | Field | Direction |
| ---: | ---: | --- | --- |
| `0` | 24 bytes | FEL CPU context | BROM/Bootloader internal |
| `24` | 4 bytes | `return_to_fel` request | Application to Bootloader |
| `28` | 4 bytes | tagged `dram_size_cache` in MiB | Bootloader to Application |

The RT-Thread application exposes this mailbox through `drv_boot_info`; callers
do not duplicate or directly access the internal structure:

```c
#include "drv_boot_info.h"

static int reboot(int argc, char **argv)
{
    if (argc >= 2)
    {
        if (!strcmp(argv[1], "fel") || !strcmp(argv[1], "FEL"))
        {
            drv_boot_info_request_fel();
        }
    }

    /* restart system */
    machine_reset();
    return 0;
}
MSH_CMD_EXPORT(reboot, reboot the system);
```

Use `drv_boot_info_dram_size_mb()` or the `dram_size` shell command to read the
capacity detected by the Bootloader. A return value of `0` means that the
mailbox tag is unavailable or invalid.

The Bootloader consumes a FEL request at its earliest reset entry, before
changing clocks, DRAM, SPI, MMU, or display state, and then enters the BROM FEL
routine. Do not call `return_to_fel` after Bootloader hardware initialization.

The Application linker script places the `.boot_mailbox` input section in
the **last 32 bytes of the lower 32 KiB SRAM window** (`0x7fe0`-`0x7fff`).
The remapped low SRAM alias is conservatively limited to 32 KiB for this shared
ABI because its layout above `0x7fff` is undocumented. The former mailbox at
`0x8fe0` was observed to lose its contents during DEBE initialization:

```
/* Memory Spaces Definitions */
MEMORY
{
    dram  (rwx) : ORIGIN = DRAM_START_ADDRESS, LENGTH = DRAM_SIZE
    mbox  (rw)  : ORIGIN = SRAM_START_ADDRESS + 32k - 32, LENGTH = 32
}

SECTIONS
{
    ...
    /* Bootloader/application mailbox for the FEL context, reboot request,
     * and detected DRAM size.
     */
    .boot_mailbox (NOLOAD):
    {
        . = ALIGN(4);
        PROVIDE(__boot_mailbox_start = .);
        KEEP(*(.boot_mailbox))
        PROVIDE(__boot_mailbox_end = .);
        . = ALIGN(4);
    } > mbox
    ...
}
```
Enter `reboot fel` in the `console of the RT-Thread` to enter FEL mode<br>
With the `reset/exec` command of `xfel` tools, the whole process of `burning and runing` can be achieved `without pressing the button` of the board


### Startup Log
```
 █████╗ ██╗     ██╗     ██╗    ██╗██╗███╗   ██╗███╗   ██╗███████╗██████╗
██╔══██╗██║     ██║     ██║    ██║██║████╗  ██║████╗  ██║██╔════╝██╔══██╗
███████║██║     ██║     ██║ █╗ ██║██║██╔██╗ ██║██╔██╗ ██║█████╗  ██████╔╝
██╔══██║██║     ██║     ██║███╗██║██║██║╚██╗██║██║╚██╗██║██╔══╝  ██╔══██╗
██║  ██║███████╗███████╗╚███╔███╔╝██║██║ ╚████║██║ ╚████║███████╗██║  ██║
╚═╝  ╚═╝╚══════╝╚══════╝ ╚══╝╚══╝ ╚═╝╚═╝  ╚═══╝╚═╝  ╚═══╝╚══════╝╚═╝  ╚═╝
------------------------------------------------
  Allwinner F Series (SUNIV) Bootloader v1.0.0
  Sep 21 2026 16:05:48       GCC 14.3.1
------------------------------------------------
Flash partition table: priority 2, 5 entries
Boot logo: 320x180 at (80,310) on 480x800
Image size: 831264
Copy nor flash 0x00100000 to ddr ram 0x0x80000000 ... OK
Starting Images..
 \ | /
- RT -     Thread Operating System
 / | \     5.3.0 build Sep 21 2026 14:34:08
 2006 - 2024 Copyright by RT-Thread team
lwIP-2.1.2 initialized!
[4] I/SFUD: Found a Winbond flash chip. Size is 16777216 bytes.
[10] I/SFUD: norflash0 flash device initialized successfully.
[16] I/SFUD: Probe SPI flash norflash0 by SPI device spiflash success.
[23] I/sal.skt: Socket Abstraction Layer initialize success.
[1232] I/transport: Features supported are:
[1234] I/transport:        - WLAN over SPI
[1239] I/transport:        - HCI over SPI
[1243] I/transport:        - BLE only
[1247] I/transport: Chip is: ESP32c6
[1251] I/vhci.dev: Host BT Support: Enabled
[1256] I/vhci.dev: BT Transport Type: vhci devices
[2351] I/WLAN.dev: wlan init success
[2371] I/WLAN.lwip: eth device init ok name:w0
[2373] I/WLAN.dev: wlan init success
[2384] I/WLAN.lwip: eth device init ok name:w1
msh />
```
