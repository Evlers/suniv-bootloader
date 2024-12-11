/*
 * Copyright (c) 2006-2024 RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-12-11     Evlers       first implementation
 */

#include <stdint.h>
#include <barrier.h>
#include "sys-cache.h"

void sys_cpu_icache_invalidate(void *addr, int size)
{
    uint32_t line_size = sys_cpu_icache_line_size();
    uint32_t start_addr = (uint32_t)addr;
    uint32_t end_addr = (uint32_t) addr + size + line_size - 1;

    dmb();
    start_addr &= ~(line_size - 1);
    end_addr &= ~(line_size - 1);
    while (start_addr < end_addr)
    {
        asm volatile ("mcr p15, 0, %0, c7, c5, 1" :: "r"(start_addr));  /* icimvau */
        start_addr += line_size;
    }
    dsb();
}

void sys_cpu_dcache_invalidate(void *addr, int size)
{
    uint32_t line_size = sys_cpu_dcache_line_size();
    uint32_t start_addr = (uint32_t)addr;
    uint32_t end_addr = (uint32_t) addr + size + line_size - 1;

    dmb();
    start_addr &= ~(line_size - 1);
    end_addr &= ~(line_size - 1);
    while (start_addr < end_addr)
    {
        asm volatile ("mcr p15, 0, %0, c7, c6, 1" :: "r"(start_addr));  /* dcimvac */
        start_addr += line_size;
    }
    dsb();
}

void sys_cpu_dcache_clean(void *addr, int size)
{
    uint32_t line_size = sys_cpu_dcache_line_size();
    uint32_t start_addr = (uint32_t)addr;
    uint32_t end_addr = (uint32_t) addr + size + line_size - 1;

    dmb();
    start_addr &= ~(line_size - 1);
    end_addr &= ~(line_size - 1);
    while (start_addr < end_addr)
    {
        asm volatile ("mcr p15, 0, %0, c7, c10, 1" :: "r"(start_addr)); /* dccmvac */
        start_addr += line_size;
    }
    dsb();
}

void sys_cpu_dcache_clean_and_invalidate(void *addr, int size)
{
    uint32_t line_size = sys_cpu_dcache_line_size();
    uint32_t start_addr = (uint32_t)addr;
    uint32_t end_addr = (uint32_t) addr + size + line_size - 1;

    dmb();
    start_addr &= ~(line_size - 1);
    end_addr &= ~(line_size - 1);
    while (start_addr < end_addr)
    {
        asm volatile ("mcr p15, 0, %0, c7, c14, 1" : : "r" (start_addr));
        start_addr += line_size;
    }
    dsb();
}
