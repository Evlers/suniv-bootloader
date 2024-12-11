/*
 * Copyright (c) 2006-2024 RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-12-11     Evlers       first implementation
 */

#ifndef _SYS_CACHE_H_
#define _SYS_CACHE_H_

static inline uint32_t sys_cpu_get_cache_type_register(void)
{
    uint32_t ctr;
    asm volatile ("mrc p15, 0, %0, c0, c0, 1" : "=r"(ctr));
    return ctr;
}

static inline uint32_t sys_cpu_icache_line_size(void)
{
    uint32_t ctr = sys_cpu_get_cache_type_register();
    return 1 << ((ctr & 0x03u) + 3);
}

static inline uint32_t sys_cpu_dcache_line_size(void)
{
    uint32_t ctr = sys_cpu_get_cache_type_register();
    return 1 << (((ctr >> 12) & 0x03u) + 3);
}

void sys_cpu_icache_invalidate(void *addr, int size);
void sys_cpu_dcache_invalidate(void *addr, int size);
void sys_cpu_dcache_clean(void *addr, int size);
void sys_cpu_dcache_clean_and_invalidate(void *addr, int size);

static inline void sys_icache_invalidate_all(void)
{
    __asm__ volatile("mcr p15, 0, %0, c7, c5, 0"::"r"(0ul));
}

#endif /* _SYS_CACHE_H_ */
