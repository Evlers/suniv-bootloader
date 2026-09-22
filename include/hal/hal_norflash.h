/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BOOT_HAL_NORFLASH_H
#define BOOT_HAL_NORFLASH_H

#include <stddef.h>
#include <stdint.h>
#include "hal_spi.h"

struct hal_norflash
{
    struct hal_spi *spi;
};

int hal_norflash_init(struct hal_norflash *flash, struct hal_spi *spi);
int hal_norflash_read(struct hal_norflash *flash, uint32_t address,
                      void *buffer, size_t size);

#endif /* BOOT_HAL_NORFLASH_H */
