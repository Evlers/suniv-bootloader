/*
 * Copyright (c) 2006-2024 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 */

#include <stddef.h>
#include <stdint.h>
#include <kservice.h>
#include <compiler.h>
#include "image.h"
#include "sys-spi.h"

#ifdef USING_SFUD
#include "sfud.h"
sfud_flash *flash_dev;
#else
#include "sys-norflash.h"
#endif

struct image_file_head
{
    uint32_t reset_addr;
    uint32_t flag;
    uint32_t reserved;
    uint32_t image_size;
};

void nor_flash_init(void)
{
    sys_spi_init();
#ifdef USING_SFUD
    sfud_init();
    flash_dev = sfud_get_device(0);
#endif
}

void nor_flash_read(uint32_t addr, void *buf, size_t size)
{
#ifdef USING_SFUD
    sfud_read(flash_dev, addr, size, (uint8_t *)buf);
#else
    sys_norflash_read(addr, buf, size);
#endif
}

void nor_flash_exit(void)
{
#ifdef USING_SFUD
    /* When using a Flash memory of 16MB or larger, sfud will switch the Flash to a 4-byte address mode.
        * If the system is reset without exiting the 4-byte address mode, the BROM will be unable to re-boot the bootloader.
        * So we need to exit 4-byte address mode before reset. */
    sfud_set_4_byte_address_mode(flash_dev, false);
#endif
    sys_spi_deinit();
}

int nor_flash_bin_image_loader(uint32_t loader_addr, uint32_t run_addr,
                               uint32_t max_size, uint32_t *loaded_size)
{
    void *run_ptr = (void *)run_addr;
    struct image_file_head *h = run_ptr;

    /* read head in images */
    nor_flash_read(loader_addr, h, sizeof(struct image_file_head));

    if (h->flag == 0xAA55AA55 &&
        h->image_size >= sizeof(struct image_file_head) &&
        h->image_size <= max_size &&
        run_addr <= UINT32_MAX - h->image_size)
    {
        kprintf("Image size: %u\r\n", h->image_size);
        kprintf("Copy nor flash 0x%08x to ddr ram 0x%p ...", loader_addr, run_ptr);
        nor_flash_read(loader_addr, run_ptr, h->image_size);
        kprintf(" OK\r\n");
        if (loaded_size)
            *loaded_size = h->image_size;
    }
    else
    {
        kprintf("Image header or configured size is invalid\r\n");
        kprintf("Startup file example:\r\n");
        kprintf("_start:\r\n"
                "    b system_vectors\r\n"
                "    .long 0xaa55aa55\r\n"
                "    .long 0\r\n"
                "    .long image_size\r\n");
        return -1;
    }

    return 0;
}
