## Allwinner suniv Bootloader

中文 | [English](README.md)

### 概述

用于 Allwinner suniv SoC（F1C100s / F1C200s）的极简引导加载程序，可引导
裸机或 RTOS 应用镜像。

### 构建和下载

同时支持 SCons 和 CMake，两者共用同一套 `Kconfig`、`defconfig` 和板级配置。

SCons 默认读取根目录 `defconfig`；可以通过环境变量 `BOOTLOADER_DEFCONFIG`
选择其他 profile。相对的 `BOOTLOADER_DEFCONFIG` 先以 SCons 执行目录为基准，
再回退到源码目录。

使用 SCons，在本目录执行：

```shell
scons --defconfig
scons --menuconfig
scons -j24
```

SCons 支持以下配置命令：

```shell
scons --defconfig
scons --olddefconfig
scons --menuconfig
scons --savedefconfig
```

使用 CMake：

```shell
export CROSS_COMPILE=/path/to/arm-none-eabi/bin/arm-none-eabi-
cmake -S . -B build
cmake --build build
```

`arm-none-eabi-*` 已在 `PATH` 中时可以省略 `CROSS_COMPILE`。

构建产物为 `build/bootloader.bin`、`bootloader.elf`、`bootloader.map` 和
`bootloader.asm`。

版本库中的 `defconfig` 作为构建目录内 `.config` 的种子，Kconfiglib 生成
`build/generated/autoconf.h`，板级解析器生成
`build/generated/board_config.h`。`CONFIG_BOOT_BOARD_CONFIG_PATH` 选择板级
JSON。板级和 Logo 的相对路径先以 defconfig 所在目录为基准，再回退到
命令执行目录，最后回退到顶层工程目录。默认 `board.json` 是 MangoPi R3 配置
（UART1 PA2/PA3、SPI0 PC0-PC3）。Flash 布局解析、分区表生成、Logo 转换、
Application 链接及烧录是独立步骤；独立构建只生成 `build/bootloader.bin`。

CMake 选项：

| 选项 | 默认值 | 用途 |
| --- | --- | --- |
| `BOOTLOADER_DEFCONFIG` | `defconfig` | Kconfig defconfig 种子 |
| `BOOTLOADER_BOARD_CONFIG` | 空 | 覆盖 Kconfig 中的板级 JSON |
| `BOOTLOADER_CONFIG_COMMAND` | `olddefconfig` | 配置阶段执行 `defconfig` 或 `olddefconfig` |
| `BOOTLOADER_PYTHON` | 自动 | 提供 kconfiglib 的解释器 |
| `CMAKE_BUILD_TYPE` | `Release` | `Release`（`-O3`）或 `Debug` |

`BOOTLOADER_DEFCONFIG` 的相对路径先以 CMake 执行目录为基准，再回退到源码目录。

没有提供 Kconfiglib 时，执行
`python3 -m pip install -r tools/kconfig/requirements.txt`。CMake 会优先选择
能导入 `kconfiglib` 的解释器；SCons 使用运行它的 Python。`RTT_EXEC_PATH`
可以为 SCons 指定 GNU Arm 工具链目录，`CROSS_COMPILE` 可覆盖两种构建系统默认的
`arm-none-eabi-` 前缀。

CMake 的配置命令与 SCons 对应：

| SCons | CMake |
| --- | --- |
| `scons --defconfig` | `cmake ... -DBOOTLOADER_CONFIG_COMMAND=defconfig` |
| `scons --olddefconfig` | `cmake ... -DBOOTLOADER_CONFIG_COMMAND=olddefconfig`（默认） |
| `scons --menuconfig` | `cmake --build build --target menuconfig` |
| `scons --savedefconfig` | `cmake --build build --target savedefconfig` |

默认的 `olddefconfig` 会保留 `build/generated/.config`；要重新从 `defconfig`
生成，删除该文件或使用 `BOOTLOADER_CONFIG_COMMAND=defconfig`。

板级集成可以在本仓库外部提供 profile（`defconfig` 加对应 `board.json`）。
profile 选择固定 app 偏移和 container 镜像格式；任何 raw 应用镜像都可以使用。

使用 SCons：

```shell
BOOTLOADER_DEFCONFIG=/path/to/profile/defconfig scons -j24
```

使用 CMake：

```shell
cmake -S . -B build-container \
    -DBOOTLOADER_DEFCONFIG=/path/to/profile/defconfig
cmake --build build-container
```

两种方式生成并烧录 container。SCons 输出到 `build/bootloader.bin`，上面的
CMake 示例输出到 `build-container/bootloader.bin`：

```shell
python3 tools/mkcontainer.py --input path/to/app.bin \
    --output path/to/app.img --load 0x80000000 --entry 0x80000000

# SCons 构建
xfel spinor write 0x00000000 build/bootloader.bin

# 或上面的 CMake 示例构建
xfel spinor write 0x00000000 build-container/bootloader.bin

xfel spinor write 0x00100000 path/to/app.img
```

默认 bin-image profile 的下载方式：

```shell
xfel spinor write 0x00000000 build/bootloader.bin
```

Bootloader 必须由 BROM 从 SPI NOR 启动。即使代码被复制到 DDR，`.data` 和
`.bss` 仍链接在 32 KiB SRAM 中，所以只把镜像写入 DDR 再执行 `xfel exec`
无法正确运行。测试时使用
`xfel spinor write 0x00000000 build/bootloader.bin`，然后 `xfel reset`。

Bootloader 构建只读取自己的 `BOOT_*` 功能配置和板级配置，不解析 Flash layout
或应用配置。Bootloader 显示 Logo 后，Application 在正常启动流程中重新初始化
显示。

### 分区表

启用 `CONFIG_BOOT_USING_PARTITION_TABLE` 时，Bootloader 从固定协议偏移
`0x0000A000` 读取两个表副本，校验表头、表项、CRC 和优先级，并完全从选中的
二进制表取得 Application 与 Logo 的位置。分区表由独立工具生成，本仓库只负责
读取。关闭该选项时，Application 偏移、最大容量、DDR 加载地址以及可选 Logo
的偏移和最大容量由 Kconfig 提供。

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

通过 `CONFIG_BOOT_LOGO_IMAGE_PATH` 指定 Pillow 支持的源图片；Logo 的相对路径
与 `CONFIG_BOOT_BOARD_CONFIG_PATH` 使用相同的解析顺序。使用任意 Pillow 脚本按照
`CONFIG_BOOT_LOGO_IMAGE_WIDTH` 和 `CONFIG_BOOT_LOGO_IMAGE_HEIGHT` 配置的十进制宽高，
把源图转换为 RGB565 `BI_BITFIELDS` BMP。默认尺寸为 320x180，缩放策略为
`contain`，背景为纯黑 `#000000`。随 Bootloader 提供的通用源图片为
`assets/logo/allwinner_boot_logo.png`。

水平对齐可选择 Left、Center 或 Right，垂直对齐可选择 Top、Center 或 Bottom，默认均为
Center。读取和校验 BMP 前，驱动先用 `CONFIG_BOOT_LOGO_BACKGROUND_COLOR` 填充显存
（默认 RGB565 `0x0000`），随后 clean D-cache，避免热复位时短暂扫描到复位前的画面。

启用分区表读取时，手工初始化设备必须同时写入分区表及选定镜像：

```shell
xfel spinor write 0x0000A000 partition-table.bin
xfel spinor write 0x0000C000 bootlogo.bmp
```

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
链接脚本将最后 64 字节（`0x7fc0`-`0x7fff`）保留给 Boot Mailbox：前 16 字节是
`boot_record`，偏移 16-31 预留扩展，FEL 上下文仍在 `0x7fe0`。其余 32704
字节用于 Bootloader 的 SRAM 链接段和各 CPU 模式栈；超出该范围会在链接时失败。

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

### Container 镜像格式

Container 镜像是 64 字节 header，加上到 `image_offset` 的填充，再跟原始
应用镜像。应用镜像保持自己的链接地址；bootloader 只拷贝镜像范围并跳转到
`entry`。

| 偏移 | 字段 | 值 |
| ---: | --- | --- |
| `0x00` | magic | `SIMG`（小端 `0x474D4953`） |
| `0x04` | version | 1 |
| `0x08` | header_size | `0x40` |
| `0x0c` | image_offset | 默认 `0x1000` |
| `0x10` | flags | bit0：存在应用镜像 CRC32 |
| `0x14` | load_address | 应用镜像装载地址 |
| `0x18` | entry | 跳转地址 |
| `0x1c` | image_size | 应用镜像长度 |
| `0x20` | image_crc32 | 标准 CRC32 |
| `0x24` | build_id | 可选 |
| `0x28..0x3f` | reserved | `0xFF` |

默认的 4 KiB header page 是 Flash 擦除块预留，不是 header 格式的一部分：
它让 header 可以单独更新而不碰应用镜像。不需要这种独立性时，把
`image_offset` 设为 `0x40` 即可。这个格式由本 bootloader 定义，不是 UF2，
也不是 Zephyr 标准；UF2 只是传输封装，Zephyr 的 `zephyr.bin` 是裸二进制。

用 `tools/mkcontainer.py` 生成：

```shell
python3 tools/mkcontainer.py --input zephyr.bin --output zephyr.img \
    --load 0x80000000 --entry 0x80000000
```

### Boot Mailbox 与返回 FEL 模式

Bootloader 与 Application 通过 `.boot_mailbox` 中固定 64 字节的
`suniv_boot_mailbox` 通信，其 ABI 如下：

| 偏移 | 大小 | 字段 | 方向 |
| ---: | ---: | --- | --- |
| `0` | 4 字节 | `boot_record.magic` = `0x424f4f54`（`BOOT`） | Bootloader |
| `4` | 4 字节 | `boot_record.version` = 1 | Bootloader |
| `8` | 4 字节 | `boot_record.flags`，bit0 = 看门狗计数有效 | Bootloader |
| `12` | 4 字节 | `boot_record.attempts` | Bootloader 写，Application 清零 |
| `16` | 16 字节 | `boot_record.reserved` | - |
| `32` | 24 字节 | `fel_context` | BROM/Bootloader 内部 |
| `56` | 4 字节 | `fel_request` | Application 到 Bootloader |
| `60` | 4 字节 | `dram_size_mb`，单位 MiB | Bootloader 到 Application |

Bootloader 每次启动都会初始化 `boot_record.magic` 和 `boot_record.version`；
`flags` 表示当前启用的能力，bit0 在启用 `CONFIG_BOOT_USING_WATCHDOG` 时置位，
只有此时 `attempts` 才有意义。FEL 上下文保持原来的绝对地址 `0x7fe0`，
`fel_request`/`dram_size_mb` 位于 `0x7ff8`/`0x7ffc`。

Application 直接写偏移 56，clean 该字的 D-cache，然后执行看门狗复位：

```c
#define SUNIV_BOOT_MAILBOX_ADDR     0x7fc0U
#define SUNIV_BOOT_MAILBOX_FEL_MAGIC 0xAA55AA55U

volatile uint32_t *request =
    (volatile uint32_t *)(SUNIV_BOOT_MAILBOX_ADDR + 56U);

*request = SUNIV_BOOT_MAILBOX_FEL_MAGIC;
cache_clean_range((void *)request, sizeof(*request));
machine_reset();
```

`cache_clean_range()` 和 `machine_reset()` 由应用或平台提供，邮箱 ABI 只定义
请求字。偏移 60 是 Bootloader 检测到的 DRAM 容量；`0` 表示不可用或无效。

Bootloader 使用该探测容量建立 MMU 映射并校验 Application 装载范围。若探测到
16 MiB 或其他不支持的容量，则在 Bootloader 搬移前请求看门狗复位并进入 BROM FEL。

Bootloader 在复位入口最早阶段消费 FEL 请求，在修改时钟、DRAM、SPI、MMU 或显示
状态之前进入 BROM FEL。Bootloader 完成硬件初始化后不要直接调用 `return_to_fel`。

Application 链接脚本将 `.boot_mailbox` 输入段放在
**低 32 KiB SRAM 窗口的最后 64 字节**（`0x7fc0`-`0x7fff`）。邮箱最前面的 16
字节是 `boot_record`（magic/version/flags/attempts），偏移 16-31 预留扩展，
FEL 上下文仍在 `0x7fe0`。开启
`CONFIG_BOOT_USING_WATCHDOG` 时，Bootloader 在跳转前把计数加一、清理该结构的
D-cache 并武装 wdt0（超时由 `CONFIG_BOOT_WATCHDOG_TIMEOUT_MS` 配置，
1-16 s，默认 16 s）；Application 首次喂狗后通过 `suniv_boot_confirm_boot()`
清零。镜像在武装之前已经完成装载，所以装载时间不计入超时，覆盖的只是跳转后到
Application 第一次喂狗之间的启动时间。连续 3 次未确认启动会打印告警并停在
FEL，不再启动 Application；进入 FEL 前会清零计数，避免下次复位仍然直接进
FEL。该选项默认关闭以兼容老项目，`evlers_reel` profile 显式打开。

无人参与的调试（例如自动化或 AI 会话）建议用
`tools/fel_debug_run.sh <image.bin> [load-address]` 加载 DDR 镜像：脚本执行
`xfel ddr`、`xfel write`，在 `exec` 之前武装看门狗，镜像卡死会自动复位 SoC，
不需要手动断电。交互式调试也可以手动执行同样的步骤。

由于低地址 SRAM 别名在 `0x7fff` 以上的布局没有明确文档，共享 ABI 保守地只使用
低 32 KiB；原邮箱地址 `0x8fe0` 实测会在 DEBE 初始化期间丢失内容，因此不再使用：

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
应用可以在自己的控制台提供 `fel` 命令；Bootloader 只定义邮箱请求。<br>
利用`xfel`工具的`reset/exec`命令，可以实现`不按板子按钮`的`烧录和运行`的整个过程


### 启动日志（bin-image 示例）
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

### 启动日志（container 示例）
```
Container image: 66044 bytes, load 0x80000000, entry 0x80000000
Copy nor flash 0x00101000 to ddr ram 0x80000000 ... OK
Starting Images..
*** Booting Zephyr OS build v4.5.0 ***
Hello from Zephyr (mangopi_r3/f1c200s)
uart:~$
```

### 许可证

Bootloader 自有代码使用 MIT 许可，见 `LICENSE`。第三方及改编组件保留各自的
许可；组件清单见 `THIRD_PARTY_NOTICES.md`，许可文本见 `LICENSES/`。
