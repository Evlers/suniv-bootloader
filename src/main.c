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
#include "sunxi_image.h"
#include "shared_data.h"
#include "fel_utils.h"
#include "image.h"

#ifndef IMAGE_FLASH_ADDR
#define IMAGE_FLASH_ADDR            (0x0000A000)
#endif
#ifndef IMAGE_RUN_ADDR
#define IMAGE_RUN_ADDR              (0x80000000)
#endif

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

int main(void)
{
    board_init();
    show_banner();

    /* check if return to FEL */
    if (shared_data.return_to_fel == 0xAA55AA55)
    {
        __fel:
        kprintf("Return to FEL mode\r\n");
        sys_uart_wait_tx_done();
        shared_data.return_to_fel = 0;
        return_to_fel(shared_data.fel_stash.sp, shared_data.fel_stash.lr);
    }

    /* loading image to runing address */
    if (nor_flash_bin_image_loader(IMAGE_FLASH_ADDR, IMAGE_RUN_ADDR))
    {
        goto __fel;
    }

    /* clean dcache */
    sys_cpu_dcache_clean((void *)IMAGE_RUN_ADDR, sys_cpu_dcache_line_size());

    /* jump to image */
    kprintf("Starting Images..\r\n");
    jump_to_image(IMAGE_RUN_ADDR);
}
