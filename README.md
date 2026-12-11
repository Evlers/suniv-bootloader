## Allwinner suniv Bootloader

[中文](README_CN.md) | English

### Overview

A minimalist bootloader for Allwinner suniv SoCs (F1C100s / F1C200s), used to
boot bare-metal or RTOS application images.

### Build and Download

SCons and CMake are both supported and share the same `Kconfig`, `defconfig`
and board profile.

SCons reads the root `defconfig` by default; set `BOOTLOADER_DEFCONFIG` in the
environment to select another profile. A relative `BOOTLOADER_DEFCONFIG`
resolves from the SCons launch directory, then from the source directory.

With SCons, from this directory:

```shell
scons --defconfig
scons --menuconfig
scons -j24
```

The supported SCons configuration commands are:

```shell
scons --defconfig
scons --olddefconfig
scons --menuconfig
scons --savedefconfig
```

With CMake:

```shell
export CROSS_COMPILE=/path/to/arm-none-eabi/bin/arm-none-eabi-
cmake -S . -B build
cmake --build build
```

`CROSS_COMPILE` is optional when `arm-none-eabi-*` is already in `PATH`.

The build produces `build/bootloader.bin`, `bootloader.elf`, `bootloader.map`
and `bootloader.asm`.

The tracked `defconfig` seeds the build-local `.config`; Kconfiglib generates
`build/generated/autoconf.h` and the board parser generates
`build/generated/board_config.h`. `CONFIG_BOOT_BOARD_CONFIG_PATH` selects the
board JSON. Relative board and Logo paths use the defconfig directory first,
then the command execution directory, then the top-level project directory.
The default `board.json` is the MangoPi R3 profile (UART1 PA2/PA3, SPI0
PC0-PC3). Flash layout parsing, partition-table generation, Logo conversion,
application linking, and flashing are separate steps; the standalone build
produces only `build/bootloader.bin`.

CMake options:

| Option | Default | Purpose |
| --- | --- | --- |
| `BOOTLOADER_DEFCONFIG` | `defconfig` | Kconfig defconfig seed |
| `BOOTLOADER_BOARD_CONFIG` | empty | override the Kconfig board JSON |
| `BOOTLOADER_CONFIG_COMMAND` | `olddefconfig` | `defconfig` or `olddefconfig` at configure time |
| `BOOTLOADER_PYTHON` | auto | interpreter providing kconfiglib |
| `CMAKE_BUILD_TYPE` | `Release` | `Release` (`-O3`) or `Debug` |

Relative `BOOTLOADER_DEFCONFIG` paths resolve from the directory where CMake is
invoked, then from the source directory.

Install Kconfiglib with
`python3 -m pip install -r tools/kconfig/requirements.txt` when it is not
already available. CMake prefers an interpreter that can import `kconfiglib`;
SCons uses the Python that runs it. `RTT_EXEC_PATH` may point SCons at the GNU
Arm toolchain; `CROSS_COMPILE` overrides the default `arm-none-eabi-` prefix
for both build systems.

The CMake configuration commands mirror SCons:

| SCons | CMake |
| --- | --- |
| `scons --defconfig` | `cmake ... -DBOOTLOADER_CONFIG_COMMAND=defconfig` |
| `scons --olddefconfig` | `cmake ... -DBOOTLOADER_CONFIG_COMMAND=olddefconfig` (default) |
| `scons --menuconfig` | `cmake --build build --target menuconfig` |
| `scons --savedefconfig` | `cmake --build build --target savedefconfig` |

The default `olddefconfig` preserves `build/generated/.config`; delete that
file (or use `BOOTLOADER_CONFIG_COMMAND=defconfig`) to re-seed from
`defconfig`.

A board integration can supply a profile (`defconfig` plus its board JSON)
outside this repository. The profile selects a fixed application offset and the
container image format; any raw application image can use it.

With SCons:

```shell
BOOTLOADER_DEFCONFIG=/path/to/profile/defconfig scons -j24
```

With CMake:

```shell
cmake -S . -B build-container \
    -DBOOTLOADER_DEFCONFIG=/path/to/profile/defconfig
cmake --build build-container
```

Generate and flash a container in either case. SCons writes
`build/bootloader.bin`; the CMake example writes
`build-container/bootloader.bin`:

```shell
python3 tools/mkcontainer.py --input path/to/app.bin \
    --output path/to/app.img --load 0x80000000 --entry 0x80000000

# SCons build
xfel spinor write 0x00000000 build/bootloader.bin

# or the CMake example build
xfel spinor write 0x00000000 build-container/bootloader.bin

xfel spinor write 0x00100000 path/to/app.img
```

Download the default bin-image profile with xfel:

```shell
xfel spinor write 0x00000000 build/bootloader.bin
```

The Bootloader must be started by the BROM from SPI NOR. Its `.data` and
`.bss` remain linked in the 32 KiB SRAM even after the code is copied to DDR,
so loading only the binary into DDR and calling `xfel exec` does not work
correctly. Use `xfel spinor write 0x00000000 build/bootloader.bin` followed by
`xfel reset` for testing.

The Bootloader build reads only its own `BOOT_*` feature settings and board
configuration. It does not parse flash-layout or application configuration.
After the Bootloader displays its logo, the Application initializes the
display again during normal startup.

### Partition table

With `CONFIG_BOOT_USING_PARTITION_TABLE=y`, the Bootloader reads two table
copies from the fixed protocol offset `0x0000A000`, validates their headers,
entries, CRCs, and priorities, and obtains all Application and Logo locations
from the selected binary table. The table is produced by separate tooling; this
repository only consumes it. With the option disabled, Kconfig supplies the fixed
Application offset, maximum size, DDR load address, and optional Logo offset
and maximum size.

### Boot Logo

`CONFIG_BOOT_USING_LOGO` enables the standalone Bootloader display path. The
driver accepts an RGB565 `BI_BITFIELDS` BMP that is no larger than the LCD or
the runtime partition/Kconfig size. It does not scale images at runtime.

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
logo paths use the same resolution order as `CONFIG_BOOT_BOARD_CONFIG_PATH`.
Convert the source to an RGB565 `BI_BITFIELDS` BMP with any Pillow-based
script, using the decimal width and height configured by
`CONFIG_BOOT_LOGO_IMAGE_WIDTH` and `CONFIG_BOOT_LOGO_IMAGE_HEIGHT`. Their
defaults are 320x180, with `contain` and a black `#000000` background. The
supplied generic source is `assets/logo/allwinner_boot_logo.png`.

The horizontal alignment can be Left, Center, or Right, and the vertical
alignment can be Top, Center, or Bottom. Both default to Center. Before reading
or validating the BMP, the driver fills the framebuffer with
`CONFIG_BOOT_LOGO_BACKGROUND_COLOR` (default RGB565 `0x0000`) and cleans the
D-cache. This prevents a warm reset from briefly scanning the previous frame.

When partition-table loading is enabled, a manually provisioned device must
receive the partition table as well as the selected images:

```shell
xfel spinor write 0x0000A000 partition-table.bin
xfel spinor write 0x0000C000 bootlogo.bmp
```

### Startup Step
```
-> BootROM loads and runs the Bootloader at SRAM 0x00000000
    -> Save the FEL context and handle a retained FEL request
        -> Initialize clocks and DRAM while executing from SRAM
            -> Copy the loadable Bootloader image to DDR 0x81F80000
                -> Continue in DDR and initialize the stacks and BSS
                    -> Initialize the console, MMU, and SPI NOR
                        -> Read the partition table, or use the Kconfig fallback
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

### Container Image Format

A container image is a 64-byte header followed by padding to `image_offset`
and the raw application image. The application image keeps its own link
address; the bootloader copies only the image range and jumps to `entry`.

| Offset | Field | Value |
| ---: | --- | --- |
| `0x00` | magic | `SIMG` (`0x474D4953` little-endian) |
| `0x04` | version | 1 |
| `0x08` | header_size | `0x40` |
| `0x0c` | image_offset | default `0x1000` |
| `0x10` | flags | bit0: application image CRC32 present |
| `0x14` | load_address | application image load address |
| `0x18` | entry | jump address |
| `0x1c` | image_size | application image length |
| `0x20` | image_crc32 | standard CRC32 |
| `0x24` | build_id | optional |
| `0x28..0x3f` | reserved | `0xFF` |

The default 4 KiB header page is a Flash erase-block reservation, not part of
the header format: it lets the header be updated without touching the
application image. Set `image_offset` to `0x40` when that independence is not
needed. The format is defined by this bootloader; it is not UF2 and not a
Zephyr standard. UF2 is only a transport container, and Zephyr's `zephyr.bin`
is a raw binary.

`tools/mkcontainer.py` creates the image:

```shell
python3 tools/mkcontainer.py --input zephyr.bin --output zephyr.img \
    --load 0x80000000 --entry 0x80000000
```

### Boot Mailbox and Return to FEL Mode

The Bootloader and application share a 64-byte `suniv_boot_mailbox` in the
`.boot_mailbox` section. Its ABI is fixed:

| Offset | Size | Field | Direction |
| ---: | ---: | --- | --- |
| `0` | 4 bytes | `boot_record.magic` = `0x424f4f54` (`BOOT`) | Bootloader |
| `4` | 4 bytes | `boot_record.version` = 1 | Bootloader |
| `8` | 4 bytes | `boot_record.flags`, bit0 = watchdog counter valid | Bootloader |
| `12` | 4 bytes | `boot_record.attempts` | Bootloader writes, Application clears |
| `16` | 16 bytes | `boot_record.reserved` | - |
| `32` | 24 bytes | `fel_context` | BROM/Bootloader internal |
| `56` | 4 bytes | `fel_request` | Application to Bootloader |
| `60` | 4 bytes | `dram_size_mb` | Bootloader to Application |

The Bootloader initializes `boot_record.magic` and `boot_record.version` on
every boot. `flags` advertises the active features: bit0 is set when the
Bootloader is built with `CONFIG_BOOT_USING_WATCHDOG`, and only then is
`attempts` meaningful. The FEL context keeps its historical absolute address
`0x7fe0`, and `fel_request`/`dram_size_mb` are at `0x7ff8`/`0x7ffc`.

The application writes the request to offset 56, flushes the D-cache for that
word, and performs a watchdog reset:

```c
#define SUNIV_BOOT_MAILBOX_ADDR      0x7fc0U
#define SUNIV_BOOT_MAILBOX_FEL_MAGIC 0xAA55AA55U

volatile uint32_t *request =
    (volatile uint32_t *)(SUNIV_BOOT_MAILBOX_ADDR + 56U);

*request = SUNIV_BOOT_MAILBOX_FEL_MAGIC;
cache_clean_range((void *)request, sizeof(*request));
machine_reset();
```

`cache_clean_range()` and `machine_reset()` are provided by the application or
platform; the mailbox ABI only defines the request word. Offset 60 carries the
DRAM size detected by the Bootloader; `0` means the value is unavailable or
invalid.

The Bootloader uses this detected capacity for its MMU map and Application
load-range validation. A 16 MiB or otherwise unsupported result requests a
watchdog reboot into BROM FEL before the Bootloader is relocated.

The Bootloader consumes a FEL request at its earliest reset entry, before
changing clocks, DRAM, SPI, MMU, or display state, and then enters the BROM FEL
routine. Do not call `return_to_fel` after Bootloader hardware initialization.

The Application linker script places the `.boot_mailbox` input section in
the **last 64 bytes of the lower 32 KiB SRAM window** (`0x7fc0`-`0x7fff`).
The remapped low SRAM alias is conservatively limited to 32 KiB for this shared
ABI because its layout above `0x7fff` is undocumented. The former mailbox at
`0x8fe0` was observed to lose its contents during DEBE initialization.

The first 16 bytes of the mailbox hold the `boot_record` block; offsets 16-31
are reserved for future fields. SRAM survives a watchdog reset, so the
Bootloader increments the counter before every jump and
the Application clears it after its first watchdog feed. After three
consecutive unconfirmed boots the Bootloader reports the reset loop and stays
in FEL instead of starting the Application. It clears the counter before
requesting FEL, so a later reset starts a fresh sequence rather than trapping
the board in FEL.

The Bootloader can arm `wdt0` immediately before the jump
(`CONFIG_BOOT_USING_WATCHDOG`, default n; timeout in
`CONFIG_BOOT_WATCHDOG_TIMEOUT_MS`, 1-16 s, default 16 s). The image is fully
loaded before arming, so the load time is not part of the timeout; only the
Application boot until its first feed is. The `evlers_reel` profile enables
the option; profiles that predate the Application boot-mailbox confirmation
keep the previous boot flow. For unattended debugging (for example an
automated or AI-driven session) load DDR images with
`tools/fel_debug_run.sh <image.bin> [load-address]`: it performs `xfel ddr`,
`xfel write`, arms the watchdog and only then executes the image, so a crashed
image resets the SoC instead of requiring a power cycle. Interactive sessions
may use the same sequence by hand.

```
/* Memory Spaces Definitions */
MEMORY
{
    sram  (rwx) : ORIGIN = SRAM_START_ADDRESS, LENGTH = 32k - 64
    mbox  (rw)  : ORIGIN = SRAM_START_ADDRESS + 32k - 64, LENGTH = 64
}

SECTIONS
{
    ...
    /* Bootloader/application mailbox: retained boot state, FEL context,
     * reboot request and detected DRAM size.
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
An application can expose a `fel` command in its console; the Bootloader
only defines the mailbox request.<br>
With the `reset/exec` command of `xfel` tools, the whole process of `burning and runing` can be achieved `without pressing the button` of the board


### Startup Log (bin-image example)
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
Copy nor flash 0x00100000 to ddr ram 0x80000000 ... OK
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

### Startup Log (container example)
```
Container image: 66044 bytes, load 0x80000000, entry 0x80000000
Copy nor flash 0x00101000 to ddr ram 0x80000000 ... OK
Starting Images..
*** Booting Zephyr OS build v4.5.0 ***
Hello from Zephyr (mangopi_r3/f1c200s)
uart:~$
```

### License

Original Bootloader code is MIT-licensed; see `LICENSE`. Third-party and
adapted components retain their own licenses. The component list is in
`THIRD_PARTY_NOTICES.md` and the license texts are under `LICENSES/`.
