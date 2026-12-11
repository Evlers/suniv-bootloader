/*
 * Copyright (c) 2024-2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef SUNIV_BOOT_MAILBOX_H
#define SUNIV_BOOT_MAILBOX_H

#include <stdint.h>

/*
 * The mailbox reserves the last 64 bytes of the reliable 32 KiB SRAM window
 * (0x7fc0-0x7fff).  The boot_record magic/version are initialized on every
 * boot; flags advertises which features are active and attempts is valid only
 * when flags has SUNIV_BOOT_RECORD_FLAG_WATCHDOG. The FEL context, request and
 * DRAM size keep their historical absolute addresses:
 *
 *   0x7fc0  boot_record.magic
 *   0x7fc4  boot_record.version
 *   0x7fc8  boot_record.flags
 *   0x7fcc  boot_record.attempts
 *   0x7fd0  boot_record.reserved[4]
 *   0x7fe0  fel_context (sp, lr, cpsr, sctlr, vbar, cr)
 *   0x7ff8  fel_request
 *   0x7ffc  dram_size_mb
 *
 * SRAM survives a watchdog reset, so the bootloader increments attempts
 * before every jump and the application clears it after its first feed.
 */
struct suniv_boot_mailbox
{
    struct
    {
        uint32_t magic;
        uint32_t version;
        uint32_t flags;
        uint32_t attempts;
        uint32_t reserved[4];
    } boot_record;
    struct
    {
        uint32_t sp;
        uint32_t lr;
        uint32_t cpsr;
        uint32_t sctlr;
        uint32_t vbar;
        uint32_t cr;
    } fel_context;
    uint32_t fel_request;
    uint32_t dram_size_mb;
};

#define SUNIV_BOOT_MAILBOX_MAGIC        0x424F4F54U /* "BOOT" */
#define SUNIV_BOOT_MAILBOX_FEL_MAGIC    0xAA55AA55U
#define SUNIV_BOOT_RECORD_VERSION        1U
#define SUNIV_BOOT_RECORD_FLAG_WATCHDOG  0x1U

extern volatile struct suniv_boot_mailbox boot_mailbox;

#endif /* SUNIV_BOOT_MAILBOX_H */
