## Allwinner F1C100s Bootloader
This is a minimalist bootloader for F1C100s/F1C200s. to boot a bare or rtos application(images)

## Build and Download
```shell
# Using scons build
scons -j24

# Using Cmake build
# Look forward to it

# Using sunxi-fel tool download bootloader
tools\sunxi\sunxi-fel.exe -p spiflash-write 0x00000000 boot.bin

# Using sunxi-fel tool download application(images)
tools\sunxi\sunxi-fel.exe -p spiflash-write 0x0000A000 rtthread.bin
```

### Starup Step
```
-> ROM Code loading bootloader to SRAM 0x00000000 address
    -> Bootloader loading self to DDR RAM 0x81F80000 address
        -> Jump to bootloader function in the DDR RAM
            -> Read file header information in the images
                -> Load the image to DDR RAM 0x80000000 address
                    -> Jump to image in the DRR RAM
```

The purpose of copying the bootloader self to the DDR RAM is to perform the image copy faster<br>
Although the bootloader ends up running in DDR RAM, it theoretically cannot exceed the SRAM size(40KB)<br>
It is worth noting that the bootloader runtime used the 0x81F80000 address of DDR RAM<br>

If F1C100s is used, the 0x81F80000 address only has 512KB of space behind it<br>
Therefore, the code, variables, and constants of the bootloader must not be larger than 512KB

### Startup Log
```
______  _____  _____  _____
| ___ \/  _  \/  _  \|_   _|
| |_/ /| | | || | | |  | |
| ___ \| | | || | | |  | |
| |_/ /\ \_/ /\ \_/ /  | |
\____/  \___/  \___/   \_/

Bootloader (Nov 24 2024 21:53:44)
Boot to SPI mode
Image size: 954388
Copy flash 0x0000a000 to ddr ram 0x0x80000000 ... OK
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