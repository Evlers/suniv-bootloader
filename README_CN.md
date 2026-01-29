## Allwinner F1C100s Bootloader

中文 | [English](README.md)

### 概述

这是一个用于F1C100s/F1C200s的极简引导加载程序，用于引导裸机或rtos应用程序(镜像)

### 构建和下载
```shell
# 使用 scons 构建
scons -j24

# 使用 sunxi-fel 工具下载 bootloader
tools\sunxi\xfel.exe spinor write 0x00000000 boot.bin

# 或者使用 xfel 工具下载到 ddr 并运行
tools\sunxi\xfel.exe ddr
tools\sunxi\xfel.exe write 0x81F80000 boot.bin
tools\sunxi\xfel.exe exec 0x81F80000
```

### 启动步骤
```
-> ROM代码加载Bootloader到SRAM的0x00000000地址并运行
    -> Bootloader将自身装载到DDR RAM的0x81F80000地址
        -> 跳转到DDR RAM中继续执行bootloader
            -> 读取Flash中镜像的文件头信息
                -> 加载映像到DDR RAM的0x80000000地址
                    -> 跳转到DRR RAM中的镜像
```

将Bootloader自身复制到DDR RAM的目的是为了更快地执行映像复制操作<br>
尽管Bootloader最终在DDR RAM中运行，但其text和data段不能超过SRAM大小(40KB)<br>
但是由于Bootlaoder可能需要返回FEL模式，FEL堆栈区域位于SRAM的顶部，因此需要保留FEL堆栈(4KB)区域<br>
所以我们没有40KB的SRAM可用，只有36KB可用于Bootloader<br>

值得注意的是，Bootloader运行时使用了DDR RAM的`0x81F80000`地址<br>
如果使用F1C100s，那么`0x81F80000`地址后面只有`512KB`的空间<br>
因此，Bootloader的text、data、和bss段的总和不能大于`512KB`

### 应用程序(镜像)文件头
```
_start:
    b system_vectors            ; 跳转到系统向量表
    .long 0xaa55aa55            ; 特殊标志 0xaa55aa55
    .long 0                     ; 预留 4 字节
    .long image_size            ; 镜像的大小

    .global system_vectors      ; 声明 system_vectors 为全局符号

system_vectors:
    b reset                     ; 跳转到复位处理程序
```
**在这个镜像文件头的定义中，`_start` 是程序的入口点，也是文件的首地址。文件头包含以下内容：**<br>
- 程序入口点（_start）：通过 b system_vectors 跳转到 system_vectors 标签的位置，启动程序。<br>
- 0xaa55aa55 标志： 紧接在入口点之后的是一个 4 字节的标志值 0xaa55aa55，这个特殊的标志用于标识镜像的开始，在 Bootloader 中用于验证镜像的有效性。<br>
- 预留空间： 紧跟在标志后的是 4 字节的空间（值为 0），这部分空间可以留作将来扩展或者做其他用途。<br>
- 镜像大小（image_size）： 接下来是镜像的大小，用 image_size 来表示。这个值通常是通过 Bootloader 读取来确定镜像的大小，以确保 Bootloader 可以正确加载整个镜像。<br>
- 程序向量（system_vectors）： 这是一个全局符号，指向程序的复位向量。通过 b reset 跳转到复位处理程序，通常用来初始化系统。<br>

### 返回到FEL模式
Bootloader支持在运行时返回`FEL`模式<br>
在Bootloader中，你可以调用`return_to_fel`来返回`FEL`模式<br>
在应用程序中，可以通过写入特定数据到连接文件中的`.sram_share_range`段来返回`FEL`模式<br>
应用程序可以通过链接文件中设置的`.sram_share_range`段写入特定的数据，`重启`到`FEL`模式<br>
下面是一个重启到FEL模式的例子(基于RT-Threads):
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

    /* watchdog reset */
    machine_reset();
    return 0;
}
MSH_CMD_EXPORT(reboot, reboot the machine);
```
`.sram_share_range`段被添加到`RT-Thread`的链接文件中，**放在Bootloader大小的最后32字节中**：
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
在`RT-Thread控制台中`输入`reboot fel`进入fel模式<br>
利用`xfel`工具的`reset/exec`命令，可以实现`不按板子按钮`的`烧录和运行`的整个过程


### 启动日志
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
