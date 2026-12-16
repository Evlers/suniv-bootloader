/*
 * Copyright (c) 2024-2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#include <stddef.h>
#include <barrier.h>
#include "boot_mailbox.h"
#include "crc32.h"

#define BOOT_ATTEMPT_LIMIT 3U

_Static_assert(sizeof(struct suniv_boot_mailbox) == 64U, "mailbox size");
_Static_assert(sizeof(struct suniv_boot_record) == 32U, "record size");
_Static_assert(offsetof(struct suniv_boot_mailbox, boot_record.magic) == 0U &&
               offsetof(struct suniv_boot_mailbox, boot_record.version) == BOOT_RECORD_VERSION_OFFSET &&
               offsetof(struct suniv_boot_mailbox, boot_record.flags) == 8U &&
               offsetof(struct suniv_boot_mailbox, boot_record.attempts) == 12U &&
               offsetof(struct suniv_boot_mailbox, boot_record.dram_size_mb) == 16U &&
               offsetof(struct suniv_boot_mailbox, boot_record.reserved) == 20U &&
               offsetof(struct suniv_boot_mailbox, boot_record.crc32) == BOOT_RECORD_CRC_OFFSET,
               "boot record ABI");
_Static_assert(offsetof(struct suniv_boot_mailbox, fel_context) == BOOT_MAILBOX_FEL_CONTEXT_OFFSET &&
               offsetof(struct suniv_fel_context, lr) == 4U &&
               offsetof(struct suniv_fel_context, cpsr) == 8U &&
               offsetof(struct suniv_fel_context, sctlr) == 12U,
               "BROM context ABI");
_Static_assert(offsetof(struct suniv_boot_mailbox, fel_request.magic) == BOOT_MAILBOX_FEL_REQUEST_OFFSET &&
               offsetof(struct suniv_boot_mailbox, fel_request.check) == BOOT_MAILBOX_FEL_CHECK_OFFSET &&
               offsetof(struct suniv_boot_mailbox, reserved) == 56U,
               "FEL request ABI");

volatile struct suniv_boot_mailbox boot_mailbox
    __attribute__((section(".boot_mailbox"), used));

static uint32_t record_crc(const struct suniv_boot_record *record)
{
    return crc32_calculate((const uint8_t *)record, offsetof(struct suniv_boot_record, crc32));
}

static int read_record(struct suniv_boot_record *record)
{
    *record = boot_mailbox.boot_record;
    return record->magic == SUNIV_BOOT_MAILBOX_MAGIC &&
           record->version == SUNIV_BOOT_RECORD_VERSION &&
           record->crc32 == record_crc(record);
}

static void publish_record(uint32_t flags, uint32_t attempts, uint32_t size_mb)
{
    struct suniv_boot_record record = {
        .magic = SUNIV_BOOT_MAILBOX_MAGIC,
        .version = SUNIV_BOOT_RECORD_VERSION,
        .flags = flags,
        .attempts = attempts,
        .dram_size_mb = size_mb,
    };

    record.crc32 = record_crc(&record);
    /* Publish the validity marker only after the payload and CRC. */
    boot_mailbox.boot_record.magic = 0U;
    dsb();
    record.magic = 0U;
    boot_mailbox.boot_record = record;
    dsb();
    boot_mailbox.boot_record.magic = SUNIV_BOOT_MAILBOX_MAGIC;
    dsb();
}

void boot_mailbox_publish_dram(uint32_t size_mb)
{
    struct suniv_boot_record record;
    uint32_t attempts = 0U;
    uint32_t flags = 0U;

#if defined(CONFIG_BOOT_USING_WATCHDOG)
    flags = SUNIV_BOOT_RECORD_FLAG_WATCHDOG;
#endif
    if (read_record(&record) && record.flags == flags)
    {
        if (flags != 0U)
            attempts = record.attempts;
        if (record.dram_size_mb == size_mb && record.attempts == attempts)
            return;
    }
    publish_record(flags, attempts, size_mb);
}

uint32_t boot_mailbox_dram_size_mb(void)
{
    struct suniv_boot_record record;

    return read_record(&record) ? record.dram_size_mb : 0U;
}

int boot_mailbox_prepare_jump(void)
{
    struct suniv_boot_record record;

    if (!read_record(&record) ||
        (record.dram_size_mb != 32U && record.dram_size_mb != 64U))
        return -1;

#if defined(CONFIG_BOOT_USING_WATCHDOG)
    if (record.attempts >= BOOT_ATTEMPT_LIMIT)
    {
        publish_record(SUNIV_BOOT_RECORD_FLAG_WATCHDOG, 0U, record.dram_size_mb);
        return BOOT_ATTEMPT_LIMIT;
    }
    publish_record(SUNIV_BOOT_RECORD_FLAG_WATCHDOG, record.attempts + 1U,
                   record.dram_size_mb);
#endif
    return 0;
}

void boot_mailbox_request_fel(void)
{
    struct suniv_boot_record record;

    /* SPI staging can leave a matching request pair over an invalid record.
     * Disarm it before repairing the record, including early init failures.
     */
    boot_mailbox.fel_request.check = 0U;
    dsb();
    if (!read_record(&record))
        publish_record(0U, 0U, 0U);
    boot_mailbox.fel_request.magic = SUNIV_BOOT_MAILBOX_FEL_MAGIC;
    dsb();
    boot_mailbox.fel_request.check = SUNIV_BOOT_MAILBOX_FEL_CHECK;
    dsb();
}
