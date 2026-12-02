/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#include <stddef.h>
#include <stdint.h>
#include "container_image.h"
#include "crc32.h"
#include "image.h"
#include "kservice.h"
#include "hal_norflash.h"

int nor_flash_container_image_loader(uint32_t flash_offset,
                                     uint32_t expected_load,
                                     uint32_t max_size,
                                     uint32_t *loaded_size,
                                     uint32_t *entry)
{
    struct container_image_header header;
    uint32_t image_crc;

    if (nor_flash_read(flash_offset, &header, sizeof(header)) != HAL_OK)
        return -1;

    if (header.magic != CONTAINER_IMAGE_MAGIC ||
        header.version != CONTAINER_IMAGE_VERSION ||
        header.header_size != CONTAINER_IMAGE_HEADER_SIZE ||
        header.image_offset < header.header_size ||
        (header.image_offset & 3U) != 0U ||
        header.image_offset > max_size ||
        header.image_size == 0U ||
        header.image_size > max_size - header.image_offset ||
        (header.flags & CONTAINER_IMAGE_FLAG_CRC32) == 0U ||
        header.load_address != expected_load ||
        (header.load_address & 3U) != 0U ||
        header.load_address > UINT32_MAX - header.image_size ||
        header.entry < header.load_address ||
        header.entry >= header.load_address + header.image_size ||
        (header.entry & 3U) != 0U)
    {
        kprintf("Container header is invalid\r\n");
        return -1;
    }

    kprintf("Container image: %u bytes, load 0x%08x, entry 0x%08x\r\n",
            header.image_size, header.load_address, header.entry);
    kprintf("Copy nor flash 0x%08x to ddr ram 0x%08x ...",
            flash_offset + header.image_offset,
            header.load_address);
    if (nor_flash_read(flash_offset + header.image_offset,
                       (void *)header.load_address,
                       header.image_size) != HAL_OK)
        return -1;
    kprintf(" OK\r\n");

    image_crc = crc32_calculate((const uint8_t *)header.load_address,
                                header.image_size);
    if (image_crc != header.image_crc32)
    {
        kprintf("Image CRC mismatch: got 0x%08x, expected 0x%08x\r\n",
                image_crc, header.image_crc32);
        return -1;
    }

    if (loaded_size)
        *loaded_size = header.image_size;
    if (entry)
        *entry = header.entry;
    return 0;
}
