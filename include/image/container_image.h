/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef CONTAINER_IMAGE_H
#define CONTAINER_IMAGE_H

#include <stdint.h>

#define CONTAINER_IMAGE_MAGIC             0x474D4953U /* "SIMG" */
#define CONTAINER_IMAGE_VERSION           1U
#define CONTAINER_IMAGE_HEADER_SIZE       0x40U
#define CONTAINER_IMAGE_FLAG_CRC32        (1U << 0)

struct container_image_header
{
    uint32_t magic;
    uint32_t version;
    uint32_t header_size;
    uint32_t image_offset;
    uint32_t flags;
    uint32_t load_address;
    uint32_t entry;
    uint32_t image_size;
    uint32_t image_crc32;
    uint32_t build_id;
    uint8_t reserved[24];
};

_Static_assert(sizeof(struct container_image_header) ==
               CONTAINER_IMAGE_HEADER_SIZE,
               "container image header must remain 64 bytes");

int nor_flash_container_image_loader(uint32_t flash_offset,
                                     uint32_t expected_load,
                                     uint32_t max_size,
                                     uint32_t *loaded_size,
                                     uint32_t *entry);

#endif /* CONTAINER_IMAGE_H */
