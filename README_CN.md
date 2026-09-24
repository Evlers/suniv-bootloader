## Allwinner F1C100s Bootloader

中文 | [English](README.md)

### 概述

这是一个用于F1C100s/F1C200s的极简引导加载程序，用于引导裸机或rtos应用程序(镜像)

### 构建和下载
```shell
# 创建或刷新独立配置，再使用 SCons 构建
scons --defconfig
scons --menuconfig
scons -j24

# 使用 xfel 将 Bootloader 写入 SPI NOR
tools\sunxi\xfel.exe spinor write 0x00000000 build\bootloader.bin

# 或者使用 xfel 工具下载到 ddr 并运行
tools\sunxi\xfel.exe ddr
tools\sunxi\xfel.exe write 0x81F80000 build\bootloader.bin
tools\sunxi\xfel.exe exec 0x81F80000
```

独立配置由 `Kconfig` 定义。版本库中的 `defconfig` 用于生成本地 `.config`，
Kconfiglib 为 SCons 生成 `build/generated/autoconf.h`。`CONFIG_BOOT_BOARD_CONFIG_PATH`
选择板级 JSON，相对路径以顶层 SCons 工程为基准。Bootloader 解析并校验该文件，然后生成
`build/generated/board_config.h`。产品 Flash 布局解析、分区表生成、Logo 转换、
Application 链接及烧录均属于上层产品仓库。独立构建只生成 `build/bootloader.bin`。
当前只支持 SCons，CMake 集成留待后续阶段扩展。

SCons 提供以下配置命令：

```shell
scons --defconfig
scons --olddefconfig
scons --menuconfig
scons --savedefconfig
```

环境没有 Kconfiglib 时，运行
`python -m pip install -r tools/kconfig/requirements.txt` 安装依赖。可以用
`RTT_EXEC_PATH` 指定 GNU Arm 工具链目录，也可以用 `CROSS_COMPILE` 修改默认的
`arm-none-eabi-` 前缀。

Bootloader 构建只读取自己的 `BOOT_*` 功能配置和板级配置，不会加载或解析上层的
Flash layout JSON 或 RT-Thread 配置。Bootloader 显示 Logo 后，Application 在正常
启动流程中重新初始化显示。

### HAL 硬件抽象层

Bootloader 的硬件访问统一通过 `include/hal` 接口完成。时钟、DRAM、GPIO、
UART、SPI、NOR Flash、MMU、显示、中断、Cache 和看门狗的上层调用不再直接
访问寄存器。生成的 `board_config.h` 向 `src/board/hal-platform.c` 提供实例、引脚、
频率和 DRAM 初始化参数，SoC 实现位于 `src/hal`。DRAM 容量以及 F1C100S/F1C200S
不再作为编译期板级选择；启动时只接受探测到的 32 或 64 MiB，并通过启动邮箱发布。
显示行为和显示参数继续由 Kconfig 管理。

只有 `hal_mmio.h` 执行必要的 volatile MMIO。部分 SUNIV 底层算法仍基于 xboot 的
MIT 许可代码，相关文件保留了原版权与许可声明；改名或重构不会消除这些义务。
原 GPL UART 实现已替换为基于 DW APB UART 寄存器语义重新实现的 MIT HAL。

上层 SCons 项目在引用 Bootloader 时只传入 defconfig 和输出目录；defconfig 再通过
`CONFIG_BOOT_BOARD_CONFIG_PATH` 选择板级 JSON。返回值公开解析后的板级与功能配置，
不让子模块依赖产品布局的内部结构：

```python
bootloader = SConscript(
    './bootloader/SConscript',
    variant_dir='build/bootloader',
    duplicate=False,
    exports={
        'BOOTLOADER_DEFCONFIG': os.path.abspath(
            'board/config/bootloader/defconfig'),
        'BOOTLOADER_OUTPUT_ROOT': os.path.abspath('build'),
    })
board = bootloader['board']
config = bootloader['config']
```

该 SConscript 会自行注册带 `--bootloader-` 前缀的四个配置命令，并负责 Kconfiglib 调用
和生成文件管理；上层项目不需要导入 Bootloader 的 Kconfig Python 实现。启用
`CONFIG_BOOT_USING_PARTITION_TABLE` 时，Bootloader 从固定协议偏移 `0x0000A000` 读取
两个表副本，校验表头、表项、CRC 和优先级，并完全从选中的二进制表取得 Application
与 Logo 的位置。分区表生成器和产品布局都在子模块之外。关闭该选项时，Application
偏移、最大容量、DDR 加载地址以及可选 Logo 的偏移和最大容量由 Kconfig 提供。

### 启动 Logo

`CONFIG_BOOT_USING_LOGO` 用于启用 Bootloader 自己的显示流程。驱动只接受不超过 LCD
分辨率及运行期分区/Kconfig 容量的 RGB565 `BI_BITFIELDS` BMP，运行时不缩放图片。

`LCD panel initialization driver` 用于选择面板侧的初始化方式。默认的
`Generic RGB panel` 不发送任何串行命令，只配置显示控制器、并行 RGB 引脚、
framebuffer 和背光；选择 `Sitronix ST7701S` 后，才会通过板级 profile 中的
CS/SCK/SDA 引脚发送现有三线串行初始化序列。两种选择继续共用独立的 LCD 时序与
极性 Kconfig 配置。

`Parallel RGB GPIO data width` 与 RGB565 framebuffer 格式相互独立。默认 16-bit
选项使用 PD1-PD11、PD13-PD21，并启用 TCON RGB565 dithering；可选 24-bit RGB888
使用 PD0-PD21 以及 PE0-PE5，并关闭输出 dithering。只有板级硬件实际连接了额外六根
PE 信号时才能选择 24-bit；这些引脚在很多 F1C100s/F1C200s 设计中会与其他外设复用。

通过 `CONFIG_BOOT_LOGO_IMAGE_PATH` 指定 Pillow 支持的源图片；相对路径以顶层 SCons
工程目录为基准。上层产品构建调用自身的 `tools/image/convert_to_rgb565_bmp.py`，按照
`CONFIG_BOOT_LOGO_IMAGE_WIDTH` 和 `CONFIG_BOOT_LOGO_IMAGE_HEIGHT` 配置的十进制宽高生成
Logo 分区镜像。默认尺寸为 320x180，
缩放策略为 `contain`，背景为纯黑
`#000000`。随 Bootloader 提供的通用源图片为
`assets/logo/allwinner_boot_logo.png`；产品专用源文件由上层产品仓库持有。

水平对齐可选择 Left、Center 或 Right，垂直对齐可选择 Top、Center 或 Bottom，默认均为
Center。读取和校验 BMP 前，驱动先用 `CONFIG_BOOT_LOGO_BACKGROUND_COLOR` 填充显存
（默认 RGB565 `0x0000`），随后 clean D-cache，避免热复位时短暂扫描到复位前的画面。

启用分区表读取时，手工初始化设备必须同时写入上层生成的分区表及选定镜像：

```shell
tools\sunxi\xfel.exe spinor write 0x0000A000 build\partition-table.bin
tools\sunxi\xfel.exe spinor write 0x0000C000 build\bootlogo.bmp
```

转换细节见上层产品仓库的图片工具文档。

### 启动步骤
```
-> BootROM 将 Bootloader 加载到 SRAM 0x00000000 并运行
    -> 保存 FEL 上下文，并处理上次复位留下的 FEL 请求
        -> 在 SRAM 中初始化时钟和 DRAM
            -> 将 Bootloader 可加载部分复制到 DDR 0x81F80000
                -> 跳转到 DDR 中继续执行，并初始化栈和 BSS
                    -> 初始化串口、MMU 和 SPI NOR
                        -> 读取 Flash 分区表，或使用 Kconfig 固定配置
                            -> 可选地读取并显示 Boot Logo
                                -> 定位、校验并加载 bootable Application
                                    -> 清理数据 Cache、失效指令 Cache
                                        -> 跳转到已加载的 Application
```

当前实现只将 `0x00000000`-`0x00007fff` 的低 32 KiB SRAM 视为可靠区域。
链接脚本将最后 32 字节（`0x7fe0`-`0x7fff`）保留给 Boot Mailbox，其余
32736 字节用于 Bootloader 的 SRAM 链接段和各 CPU 模式栈；超出该范围会在链接时失败。

Bootloader 的可加载部分会复制到 DDR `0x81F80000` 后继续执行，以加快后续操作；
但初始镜像仍由 BootROM 装入 SRAM，数据、BSS 和栈也继续受上述 32 KiB SRAM
布局约束。因此 Bootloader 的实际容量上限由 SRAM 链接区域决定，而不是由
F1C100S 上 `0x81F80000` 之后剩余的 512 KiB DDR 空间决定。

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

### Boot Mailbox 与返回 FEL 模式

Bootloader 与 Application 通过 `.boot_mailbox` 中固定 32 字节的
`suniv_boot_mailbox` 通信，其 ABI 如下：

| 偏移 | 大小 | 字段 | 方向 |
| ---: | ---: | --- | --- |
| `0` | 24 字节 | FEL CPU 上下文 | BROM/Bootloader 内部 |
| `24` | 4 字节 | `return_to_fel` 请求 | Application 到 Bootloader |
| `28` | 4 字节 | 已校验的 `dram_size_mb`，单位 MiB | Bootloader 到 Application |

RT-Thread Application 通过 `drv_boot_info` 访问邮箱，不应复制或直接访问内部结构：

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

    /* watchdog reset */
    machine_reset();
    return 0;
}
MSH_CMD_EXPORT(reboot, reboot the machine);
```

Application 可调用 `drv_boot_info_dram_size_mb()`，也可在控制台执行 `dram_size`，
读取 Bootloader 检测到的 DRAM 容量。返回 `0` 表示邮箱标签不存在或无效。

Bootloader 使用该探测容量建立 MMU 映射并校验 Application 装载范围。若探测到
16 MiB 或其他不支持的容量，则在 Bootloader 搬移前请求看门狗复位并进入 BROM FEL。

Bootloader 在复位入口最早阶段消费 FEL 请求，在修改时钟、DRAM、SPI、MMU 或显示
状态之前进入 BROM FEL。Bootloader 完成硬件初始化后不要直接调用 `return_to_fel`。

Application 链接脚本将 `.boot_mailbox` 输入段放在
**低 32 KiB SRAM 窗口的最后 32 字节**（`0x7fe0`-`0x7fff`）。由于低地址 SRAM
别名在 `0x7fff` 以上的布局没有明确文档，共享 ABI 保守地只使用低 32 KiB；原邮箱
地址 `0x8fe0` 实测会在 DEBE 初始化期间丢失内容，因此不再使用：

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
