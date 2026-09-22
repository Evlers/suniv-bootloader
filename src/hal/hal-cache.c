/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>

#include <barrier.h>

#include "hal_cache.h"

typedef void (*hal_cache_line_operation_t)(uint32_t address);

struct hal_cache_range
{
    uint32_t current;
    uint32_t last;
    uint32_t line_size;
};

static int hal_cache_range_prepare(void *address, int size,
                                   uint32_t line_size,
                                   struct hal_cache_range *range)
{
    uint32_t first;
    uint32_t last_byte;
    uint32_t line_mask;

    if ((size <= 0) || (line_size == 0U) ||
        ((line_size & (line_size - 1U)) != 0U))
    {
        return 0;
    }

    first = (uint32_t)address;
    last_byte = first + (uint32_t)size - 1U;
    if (last_byte < first)
    {
        return 0;
    }

    line_mask = line_size - 1U;
    range->current = first & ~line_mask;
    range->last = last_byte & ~line_mask;
    range->line_size = line_size;
    return 1;
}

static void hal_cache_apply_range(struct hal_cache_range *range,
                                  hal_cache_line_operation_t operation)
{
    dmb();
    for (;;)
    {
        operation(range->current);
        if (range->current == range->last)
        {
            break;
        }
        range->current += range->line_size;
    }
    dsb();
}

static void hal_icache_invalidate_line(uint32_t address)
{
    __asm__ volatile ("mcr p15, 0, %0, c7, c5, 1" :: "r" (address) : "memory");
}

static void hal_dcache_invalidate_line(uint32_t address)
{
    __asm__ volatile ("mcr p15, 0, %0, c7, c6, 1" :: "r" (address) : "memory");
}

static void hal_dcache_clean_line(uint32_t address)
{
    __asm__ volatile ("mcr p15, 0, %0, c7, c10, 1" :: "r" (address) : "memory");
}

static void hal_dcache_clean_and_invalidate_line(uint32_t address)
{
    __asm__ volatile ("mcr p15, 0, %0, c7, c14, 1" :: "r" (address) : "memory");
}

void hal_cpu_icache_invalidate(void *address, int size)
{
    struct hal_cache_range range;

    if (!hal_cache_range_prepare(address, size, hal_cpu_icache_line_size(),
                                 &range))
    {
        return;
    }

    hal_cache_apply_range(&range, hal_icache_invalidate_line);
    isb();
}

void hal_cpu_dcache_invalidate(void *address, int size)
{
    struct hal_cache_range range;

    if (hal_cache_range_prepare(address, size, hal_cpu_dcache_line_size(),
                                &range))
    {
        hal_cache_apply_range(&range, hal_dcache_invalidate_line);
    }
}

void hal_cpu_dcache_clean(void *address, int size)
{
    struct hal_cache_range range;

    if (hal_cache_range_prepare(address, size, hal_cpu_dcache_line_size(),
                                &range))
    {
        hal_cache_apply_range(&range, hal_dcache_clean_line);
    }
}

void hal_cpu_dcache_clean_and_invalidate(void *address, int size)
{
    struct hal_cache_range range;

    if (hal_cache_range_prepare(address, size, hal_cpu_dcache_line_size(),
                                &range))
    {
        hal_cache_apply_range(&range,
                              hal_dcache_clean_and_invalidate_line);
    }
}
