/*
 * Copyright (c) 2024-2026 Evlers
 *
 * SPDX-License-Identifier: MIT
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
#include "hal_norflash.h"
#include "hal_platform.h"

#ifdef USING_SFUD
#include "sfud.h"
sfud_flash *flash_dev;
#else
static struct hal_norflash boot_flash;
#endif

struct image_file_head
{
    uint32_t reset_addr;
    uint32_t flag;
    uint32_t reserved;
    uint32_t image_size;
};

int nor_flash_init(void)
{
    struct hal_spi *spi = hal_platform_boot_spi();
    const struct hal_platform_config *config = hal_platform_config_get();
    int status = hal_spi_init(spi, &config->boot_flash_spi);

    if (status != HAL_OK)
        return status;
#ifdef USING_SFUD
    if (sfud_init() != SFUD_SUCCESS)
        return HAL_ERROR;
    flash_dev = sfud_get_device(0);
    return flash_dev != NULL ? HAL_OK : HAL_ERROR;
#else
    return hal_norflash_init(&boot_flash, spi);
#endif
}

int nor_flash_read(uint32_t addr, void *buf, size_t size)
{
#ifdef USING_SFUD
    return sfud_read(flash_dev, addr, size, (uint8_t *)buf) == SFUD_SUCCESS ?
           HAL_OK : HAL_ERROR;
#else
    return hal_norflash_read(&boot_flash, addr, buf, size);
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
    hal_spi_deinit(hal_platform_boot_spi());
}

int nor_flash_bin_image_loader(uint32_t loader_addr, uint32_t run_addr,
                               uint32_t max_size, uint32_t *loaded_size)
{
    void *run_ptr = (void *)run_addr;
    struct image_file_head *h = run_ptr;

    /* read head in images */
    if (nor_flash_read(loader_addr, h, sizeof(struct image_file_head)) != HAL_OK)
        return -1;

    if (h->flag == 0xAA55AA55 &&
        h->image_size >= sizeof(struct image_file_head) &&
        h->image_size <= max_size &&
        run_addr <= UINT32_MAX - h->image_size)
    {
        kprintf("Image size: %u\r\n", h->image_size);
        kprintf("Copy nor flash 0x%08x to ddr ram 0x%08x ...",
                loader_addr, run_addr);
        if (nor_flash_read(loader_addr, run_ptr, h->image_size) != HAL_OK)
            return -1;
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
