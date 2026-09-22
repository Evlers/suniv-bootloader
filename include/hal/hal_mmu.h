/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BOOT_HAL_MMU_H
#define BOOT_HAL_MMU_H

#include <stdint.h>

struct hal_mmu_region
{
    uint32_t virtual_address;
    uint32_t physical_address;
    uint32_t size;
    uint8_t type;
};

struct hal_mmu_config
{
    uint32_t translation_table_address;
    const struct hal_mmu_region *regions;
    uint32_t region_count;
};

int hal_mmu_init(const struct hal_mmu_config *config);

#endif /* BOOT_HAL_MMU_H */
