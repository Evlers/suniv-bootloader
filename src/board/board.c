/*
 * Copyright (c) 2006-2024 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 */

#include <stdint.h>
#include "board.h"
#include "hal_platform.h"
#include "kservice.h"
#include "boot_mailbox.h"

void board_init (void)
{
    (void)hal_platform_init();
    kprintf("DRAM Base: 0x%08X, Size: %u MB\r\n", hal_platform_config_get()->dram.base, hal_platform_config_get()->dram.expected_size_mb);
    kprintf("DRAM Cache Size: %u MB\r\n", boot_mailbox.dram_size_cache & DRAM_SIZE_CACHE_MASK);
}
