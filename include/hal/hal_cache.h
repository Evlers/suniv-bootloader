/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BOOT_HAL_CACHE_H
#define BOOT_HAL_CACHE_H

#include <stdint.h>

static inline uint32_t hal_cpu_cache_type_register(void)
{
    uint32_t value;

    __asm__ volatile ("mrc p15, 0, %0, c0, c0, 1" : "=r" (value));
    return value;
}

static inline uint32_t hal_cpu_icache_line_size(void)
{
    const uint32_t size_encoding = hal_cpu_cache_type_register() & 0x3U;

    return 8U << size_encoding;
}

static inline uint32_t hal_cpu_dcache_line_size(void)
{
    const uint32_t size_encoding =
        (hal_cpu_cache_type_register() >> 12) & 0x3U;

    return 8U << size_encoding;
}

void hal_cpu_icache_invalidate(void *address, int size);
void hal_cpu_dcache_invalidate(void *address, int size);
void hal_cpu_dcache_clean(void *address, int size);
void hal_cpu_dcache_clean_and_invalidate(void *address, int size);

#endif /* BOOT_HAL_CACHE_H */
