/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BOOT_HAL_DRAM_H
#define BOOT_HAL_DRAM_H

#include <stdint.h>
#include "hal_common.h"

#define DRAM_SIZE_CACHE_TAG     (((uint32_t)'X') << 24)
#define DRAM_SIZE_CACHE_MASK    0x00FFFFFFU

enum hal_dram_type
{
    HAL_DRAM_SDR = 0,
    HAL_DRAM_DDR = 1,
    HAL_DRAM_MDDR = 2,
};

struct hal_dram_config
{
    uint32_t base;
    uint32_t expected_size_mb;
    uint32_t clock_hz;
    uint8_t access_mode;
    uint8_t chip_selects;
    uint8_t ddr8_remap;
    uint8_t type;
    uint8_t bus_width;
    uint8_t column_width;
    uint8_t row_width;
    uint8_t banks;
    uint8_t cas;
    uint32_t timeout_cycles;
    volatile uint32_t *size_cache;
};

int hal_dram_init(const struct hal_dram_config *config,
                  uint32_t *detected_size_mb);

#endif /* BOOT_HAL_DRAM_H */
