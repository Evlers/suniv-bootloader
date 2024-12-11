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
#include "sys-cache.h"
#include "sunxi_image.h"
#include "shared_data.h"
#include "fel_utils.h"
#include "image.h"

#define IMAGE_FLASH_ADDR            (0x0000A000)
#define IMAGE_RUN_ADDR              (0x80000000)

extern void wait_uart_tx_done(void);

void show_banner (void)
{
    /* https://patorjk.com/software/taag */
    kprintf("\r\n______  _____  _____  _____\r\n");
    kprintf("| ___ \\/  _  \\/  _  \\|_   _|\r\n");
    kprintf("| |_/ /| | | || | | |  | |  \r\n");
    kprintf("| ___ \\| | | || | | |  | |  \r\n");
    kprintf("| |_/ /\\ \\_/ /\\ \\_/ /  | |  \r\n");
    kprintf("\\____/  \\___/  \\___/   \\_/  \r\n");
    kprintf("\r\nBootloader (%s %s)\r\n", __DATE__, __TIME__);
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
        wait_uart_tx_done();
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
