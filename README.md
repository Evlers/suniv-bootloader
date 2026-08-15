## Allwinner F1C100s Bootloader

[中文](README_CN.md) | English

### Overview

This is a minimalist bootloader for F1C100s/F1C200s, to boot a baremetal or rtos application(images)

### Build and Download
```shell
# Using scons build
scons -j24

# Using sunxi-fel tool download bootloader
tools\sunxi\xfel.exe spinor write 0x00000000 boot.bin

# Or Using xfel tools download to ddr and running
tools\sunxi\xfel.exe ddr
tools\sunxi\xfel.exe write 0x81F80000 boot.bin
tools\sunxi\xfel.exe exec 0x81F80000
```

### Startup Step
```
-> ROM Code loading bootloader to SRAM 0x00000000 address
    -> Bootloader loading self to DDR RAM 0x81F80000 address
        -> Jump to DDR RAM to continue executing the bootloader
            -> Read file header information in the images
                -> Load the image to DDR RAM 0x80000000 address
                    -> Jump to image in the DRR RAM
```

The purpose of copying the bootloader self to the DDR RAM is to perform the image copy faster<br>
Although the bootloader ends up running in DDR RAM, its text and data section cannot exceed the SRAM size(40KB)<br>
But since FEL mode may need to be returned, fel stack area is on top of the SRAM, so the FEL stack(4KB) area needs to be preserved<br>
So we don't have 40KB of SRAM, only `36KB` for the bootloader<br>

It is worth noting that the bootloader runtime used the `0x81F80000` address of DDR RAM<br>
If F1C100s is used, the `0x81F80000` address only has 512KB of space behind it<br>
Therefore, the text, data, and bss section of the bootloader must not be larger than 512KB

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

### Return to FEL Mode
The application can restart into `FEL` mode by writing the request signature
to `.sram_share_range` and issuing a watchdog reset. The Bootloader consumes
that request at its earliest reset entry, before changing clocks, DRAM, SPI,
MMU, or display state, and then enters the BROM FEL routine. Do not call
`return_to_fel` after Bootloader hardware initialization.
Here is an example of reworking to FEL mode (based on RT-Threads):
```c
struct shared_data
{
    struct
    {
        uint32_t sp;
        uint32_t lr;
        uint32_t cpsr;
        uint32_t sctlr;
        uint32_t vbar;
        uint32_t cr;
    } fel_stash;                /* save the context of the fel */
    uint32_t return_to_fel;     /* write AA55AA55 bootloader will enters FEL mode */
};

/* Shared data located in the SRAM region, which is not cleared during a reset */
struct shared_data shared_data __attribute__((section(".sram_share_range")));

static int reboot(int argc, char **argv)
{
    if (argc >= 2)
    {
        if (!strcmp(argv[1], "fel") || !strcmp(argv[1], "FEL"))
        {
            /* Writes a special flag to shared memory that will not be cleared during a reset */
            shared_data.return_to_fel = 0xAA55AA55;
            rt_kprintf("write flag(0x%08x) to address: %p\n",
                        shared_data.return_to_fel, &shared_data.return_to_fel);
        }
    }

    /* restart system */
    machine_reset();
    return 0;
}
MSH_CMD_EXPORT(reboot, reboot the system);
```
The `.sram_share_range` section is added to the `link` file in the application(image), **placed in the last 32 bytes of boot size**:
```
/* Memory Spaces Definitions */
MEMORY
{
    dram  (rwx) : ORIGIN = DRAM_START_ADDRESS, LENGTH = DRAM_SIZE
    share (rwx) : ORIGIN = SRAM_START_ADDRESS + 36k - 32, LENGTH = 32
}

SECTIONS
{
    ...
    /* The range of shared memory used for flags,
     * For FEL stash and OTA information sharing.
     */
    .share_range (NOLOAD):
    {
        . = ALIGN(4);
        PROVIDE(__sram_share_range_start = .);
        KEEP(*(.sram_share_range))
        PROVIDE(__sram_share_range_end = .);
        . = ALIGN(4);
    } > share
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
--------------------------------------
  Allwinner F1C100s Bootloader
  Jan 29 2026 21:17:34    GCC 10.3.1
--------------------------------------
Image size: 1295276
Copy nor flash 0x0000a000 to ddr ram 0x0x80000000 ... OK
Starting Images..

 \ | /
- RT -     Thread Operating System
 / | \     5.0.2 build Nov 22 2024 21:41:26
 2006 - 2022 Copyright by RT-Thread team
lwIP-2.0.3 initialized!
[I/SFUD] Found a Winbond flash chip. Size is 16777216 bytes.
[I/SFUD] norflash flash device initialized successfully.
[I/SFUD] Probe SPI flash norflash by SPI device spi00 success.
[I/FAL] RT-Thread Flash Abstraction Layer initialize success.
[Flash] EasyFlash V4.1.0 is initialize success.
[Flash] You can get the latest version on https://github.com/armink/EasyFlash .
[I/sal.skt] Socket Abstraction Layer initialize success.
[I/FAL] The FAL block device (filesystem) created successfully
RT-Thread WiFi Host Drivers (WHD)
You can get the latest version on https://github.com/Evlers/rt-thread_wifi-host-driver
WLAN MAC Address : C0:AE:FD:00:10:4B
WLAN Firmware    : wl0: Jul 31 2023 06:07:24 version 13.10.271.305 (f2b5c53 CY) FWID 01-e6b954e
WLAN CLM         : API: 18.2 Data: 9.10.0 Compiler: 1.36.1 ClmImport: 1.34.1 Creation: 2022-08-16 03:35:21
WHD VERSION      : 3.1.0.23284 : v3.1.0 : GCC 10.3 : 2024-03-21 22:57:11 +0800
[I/WLAN.dev] wlan init success
[I/WLAN.lwip] eth device init ok name:w0
[I/WLAN.dev] wlan init success
[I/WLAN.lwip] eth device init ok name:w1
msh />
```
