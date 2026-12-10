/*
 * Copyright (c) 2024-2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 */

#ifndef _IMAGE_H_
#define _IMAGE_H_

#include <stddef.h>
#include <stdint.h>

int nor_flash_init(void);
int nor_flash_read(uint32_t addr, void *buf, size_t size);
void nor_flash_exit(void);
int nor_flash_bin_image_loader(uint32_t loader_addr, uint32_t run_addr,
                               uint32_t max_size, uint32_t *image_size);

#endif /* _IMAGE_H_ */
