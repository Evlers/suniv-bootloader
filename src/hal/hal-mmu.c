/*
 * hal-mmu.c
 *
 * Copyright(c) 2007-2023 Jianjun Jiang <8192542@qq.com>
 * Modifications Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 *
 * Derived from the xboot ARMv5 MMU setup and refactored to consume a runtime
 * memory map instead of embedding a board-specific DRAM size.
 * See LICENSES/xboot-MIT.txt for the complete license notice.
 */

#include <arm32.h>
#include <barrier.h>
#include "hal_common.h"
#include "hal_mmu.h"

#define MMU_SECTION_SIZE       (1U << 20)

static inline void mmu_ttb_set(uint32_t base)
{
    __asm__ __volatile__("mcr p15, 0, %0, c2, c0, 0" : : "r" (base) : "memory");
}

static inline void mmu_domain_set(uint32_t domain)
{
    __asm__ __volatile__("mcr p15, 0, %0, c3, c0, 0" : : "r" (domain) : "memory");
}

static inline void mmu_invalidate_tlb(void)
{
    __asm__ __volatile__("mcr p15, 0, %0, c8, c7, 0" : : "r" (0));
    dsb();
    isb();
}

static int map_sections(uint32_t *table, const struct hal_mmu_region *region)
{
    uint32_t virtual_section;
    uint32_t physical_section;
    uint32_t count;

    if (region->size == 0U ||
        ((region->virtual_address | region->physical_address | region->size) &
         (MMU_SECTION_SIZE - 1U)) != 0U || region->type > 3U)
        return HAL_INVALID;

    virtual_section = region->virtual_address / MMU_SECTION_SIZE;
    physical_section = region->physical_address / MMU_SECTION_SIZE;
    count = region->size / MMU_SECTION_SIZE;
    while (count-- != 0U)
    {
        table[virtual_section++] = (physical_section++ << 20) |
            (1U << 16) | (3U << 10) | ((uint32_t)region->type << 2) | 2U;
    }
    return HAL_OK;
}

int hal_mmu_init(const struct hal_mmu_config *config)
{
    uint32_t *table;
    uint32_t index;

    if (config == NULL || config->regions == NULL ||
        config->region_count == 0U ||
        (config->translation_table_address & 0x3FFFU) != 0U)
        return HAL_INVALID;

    table = (uint32_t *)config->translation_table_address;
    for (index = 0U; index < 4096U; index++)
        table[index] = 0U;
    for (index = 0U; index < config->region_count; index++)
    {
        if (map_sections(table, &config->regions[index]) != HAL_OK)
            return HAL_INVALID;
    }

    mmu_ttb_set(config->translation_table_address);
    mmu_invalidate_tlb();
    mmu_domain_set(3U);
    arm32_mmu_enable();
    arm32_icache_enable();
    arm32_dcache_enable();
    return HAL_OK;
}
