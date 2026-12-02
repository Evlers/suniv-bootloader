/*
 * Copyright (c) 2024-2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 * 2026-12-02     Evlers       rewrite the BROM header for MIT licensing
 */

#include <stdint.h>

#include "boot0_header.h"

extern uint32_t __spl_size[];

const __attribute__((section(".boot0_head"))) struct suniv_boot0_header boot_head = {
        .branch = SUNIV_BOOT0_BRANCH,
        .magic = SUNIV_BOOT0_MAGIC_BYTES,
        .checksum = 0,
        .image_size = (uint32_t)__spl_size,
        .spl_mark = SUNIV_BOOT0_SPL_MARK_BYTES,
        .fel_script = 0,
        .fel_script_len = 0,
        .dt_name_offset = 0,
        .dram_size = 0,
        .boot_media = 0,
};
