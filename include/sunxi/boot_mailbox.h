/*
 * Copyright (c) 2024-2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef SUNIV_BOOT_MAILBOX_H
#define SUNIV_BOOT_MAILBOX_H

#define SUNIV_BOOT_MAILBOX_MAGIC         0x424F4F54U /* "BOOT" */
#define SUNIV_BOOT_RECORD_VERSION        3U
#define SUNIV_BOOT_RECORD_FLAG_WATCHDOG  0x1U
#define SUNIV_BOOT_MAILBOX_FEL_MAGIC     0xAA55AA55U
#define SUNIV_BOOT_MAILBOX_FEL_CHECK     0x55AA55AAU

/* Also used by the stackless BROM entry path in fel_utils.S. */
#define BOOT_RECORD_VERSION_OFFSET       4
#define BOOT_RECORD_CRC_OFFSET           28
#define BOOT_MAILBOX_FEL_CONTEXT_OFFSET  32
#define BOOT_MAILBOX_FEL_REQUEST_OFFSET  48
#define BOOT_MAILBOX_FEL_CHECK_OFFSET    52

#ifndef __ASSEMBLER__
#include <stdint.h>

/* SRAM 0xB000..0xB03F. All fields are little-endian 32-bit words.
 * xfel SPI staging can overwrite this window. A FEL request is accepted
 * only once and requires both request words and a valid boot record.
 */
struct suniv_boot_record
{
    uint32_t magic;         /* Publish last. */
    uint32_t version;
    uint32_t flags;
    uint32_t attempts;      /* Consecutive unconfirmed handoffs. */
    uint32_t dram_size_mb;  /* MiB, or zero if no capacity was detected. */
    uint32_t reserved[2];   /* Write zero, included in the CRC. */
    uint32_t crc32;         /* CRC-32/IEEE over bytes 0..27. */
};

struct suniv_fel_context
{
    uint32_t sp;
    uint32_t lr;
    uint32_t cpsr;
    uint32_t sctlr;
};

struct suniv_fel_request
{
    uint32_t magic;
    uint32_t check;         /* Commit last, consume even on rejection. */
};

struct suniv_boot_mailbox
{
    struct suniv_boot_record boot_record; /* 0xB000 */
    struct suniv_fel_context fel_context; /* 0xB020, saved by BROM entry code */
    struct suniv_fel_request fel_request; /* 0xB030 */
    uint32_t reserved[2];                 /* 0xB038, unused */
};

extern volatile struct suniv_boot_mailbox boot_mailbox;

/* These helpers also run before relocation, without initialized BSS. */
void boot_mailbox_publish_dram(uint32_t size_mb);
uint32_t boot_mailbox_dram_size_mb(void);
void boot_mailbox_request_fel(void);

/* Return zero to jump, a positive failure count on a watchdog loop,
 * or a negative value if the handoff record was lost.
 */
int boot_mailbox_prepare_jump(void);

#endif /* !__ASSEMBLER__ */
#endif /* SUNIV_BOOT_MAILBOX_H */
