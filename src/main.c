/*
 * Copyright (c) 2006-2024 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 */

#include <stdint.h>
#include <kservice.h>
#include <compiler.h>
#include "board.h"
#include "sys-uart.h"
#include "sys-cache.h"
#include "io.h"
#include "sunxi_image.h"
#include "shared_data.h"
#include "image.h"

#ifndef IMAGE_FLASH_ADDR
#define IMAGE_FLASH_ADDR            (0x0000A000)
#endif
#ifndef IMAGE_RUN_ADDR
#define IMAGE_RUN_ADDR              (0x80000000)
#endif

#define FEL_REQUEST_MAGIC        0xAA55AA55U
#define SUNIV_WDOG_BASE          0x01C20CA0U
#define SUNIV_WDOG_CTRL          (SUNIV_WDOG_BASE + 0x10U)
#define SUNIV_WDOG_CFG           (SUNIV_WDOG_BASE + 0x14U)
#define SUNIV_WDOG_MODE          (SUNIV_WDOG_BASE + 0x18U)
#define SUNIV_WDOG_RESTART_KEY   ((0x0A57U << 1) | 1U)

void show_banner (void)
{
    /* \x1b[2J\x1b[;H - ANSI ESC sequence for clear screen */
    kprintf("\x1b[2J\x1b[;H");

    /* https://patorjk.com/software/taag DOS Rebel   coder mini Ansi Shadow*/
    // kprintf("\r\n______  _____  _____  _____\r\n");
    // kprintf("| ___ \\/  _  \\/  _  \\|_   _|\r\n");
    // kprintf("| |_/ /| | | || | | |  | |  \r\n");
    // kprintf("| ___ \\| | | || | | |  | |  \r\n");
    // kprintf("| |_/ /\\ \\_/ /\\ \\_/ /  | |  \r\n");
    // kprintf("\\____/  \\___/  \\___/   \\_/  \r\n");
    kprintf(" █████╗ ██╗     ██╗     ██╗    ██╗██╗███╗   ██╗███╗   ██╗███████╗██████╗ \r\n");
    kprintf("██╔══██╗██║     ██║     ██║    ██║██║████╗  ██║████╗  ██║██╔════╝██╔══██╗ \r\n");
    kprintf("███████║██║     ██║     ██║ █╗ ██║██║██╔██╗ ██║██╔██╗ ██║█████╗  ██████╔╝ \r\n");
    kprintf("██╔══██║██║     ██║     ██║███╗██║██║██║╚██╗██║██║╚██╗██║██╔══╝  ██╔══██╗ \r\n");
    kprintf("██║  ██║███████╗███████╗╚███╔███╔╝██║██║ ╚████║██║ ╚████║███████╗██║  ██║ \r\n");
    kprintf("╚═╝  ╚═╝╚══════╝╚══════╝ ╚══╝╚══╝ ╚═╝╚═╝  ╚═══╝╚═╝  ╚═══╝╚══════╝╚═╝  ╚═╝ \r\n");

    kprintf("-----------------------------------------\r\n");
    kprintf("  Allwinner F Series (SUNIV) Bootloader\r\n");
    kprintf("  %s %s  ", __DATE__, __TIME__);
#if defined(__ARMCC_VERSION)
    kprintf("  ARM CLANG %u", __ARMCC_VERSION);
#elif defined(__ICCARM__)
    kprintf("  IAR %u", __VER__);
#elif defined(__GNUC__)
    kprintf("  GCC %u.%u.%u", __GNUC__, __GNUC_MINOR__, __GNUC_PATCHLEVEL__);
#else
    kprintf("UNKNOWN CC");
#endif
    kprintf("\r\n");
    kprintf("-----------------------------------------\r\n");
}

static void jump_to_image(uint32_t run_addr)
{
    void *run_ptr = (void*)run_addr;
    void (*jump)(void) = run_ptr;
    jump();
}

static void request_fel_reboot(void)
{
    kprintf("Resetting into FEL mode\r\n");
    sys_uart_wait_tx_done();

    /* The reset preserves the SRAM request. The next Bootloader entry handles
     * it before touching clocks or peripherals, then enters the BROM FEL code. */
    shared_data.return_to_fel = FEL_REQUEST_MAGIC;
    write32(SUNIV_WDOG_CFG, 1U);
    write32(SUNIV_WDOG_MODE, 0U);
    write32(SUNIV_WDOG_MODE, 1U);
    write32(SUNIV_WDOG_CTRL, SUNIV_WDOG_RESTART_KEY);

    while (1)
    {
    }
}

int main(void)
{
    board_init();
    show_banner();

    /* loading image to runing address */
    if (nor_flash_bin_image_loader(IMAGE_FLASH_ADDR, IMAGE_RUN_ADDR))
    {
        request_fel_reboot();
    }

    /* clean dcache */
    sys_cpu_dcache_clean((void *)IMAGE_RUN_ADDR, sys_cpu_dcache_line_size());

    /* jump to image */
    kprintf("Starting Images..\r\n");
    jump_to_image(IMAGE_RUN_ADDR);
}
