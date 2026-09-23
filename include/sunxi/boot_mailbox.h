/*
 * Copyright (c) 2024-2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef SUNIV_BOOT_MAILBOX_H
#define SUNIV_BOOT_MAILBOX_H

#include <stdint.h>

struct suniv_boot_mailbox
{
    struct
    {
        uint32_t sp;
        uint32_t lr;
        uint32_t cpsr;
        uint32_t sctlr;
        uint32_t vbar;
        uint32_t cr;
    } fel_stash;
    uint32_t return_to_fel;
    uint32_t dram_size_cache;
};

extern volatile struct suniv_boot_mailbox boot_mailbox;

#endif /* SUNIV_BOOT_MAILBOX_H */
