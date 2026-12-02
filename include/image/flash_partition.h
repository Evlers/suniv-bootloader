/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-08-13     Evlers       first implementation
 */

#ifndef _FLASH_PARTITION_H_
#define _FLASH_PARTITION_H_

#include <stdint.h>

/* Stable on-flash partition-table protocol. The partition-table generator must
 * emit this format at the fixed bootstrap location below. */
#define FLASH_PARTITION_TABLE_MAGIC              0x31545046U
#define FLASH_PARTITION_TABLE_VERSION            1U
#define FLASH_PARTITION_TABLE_OFFSET             0x0000A000U
#define FLASH_PARTITION_TABLE_HEADER_SIZE        32U
#define FLASH_PARTITION_TABLE_ENTRY_SIZE         48U
#define FLASH_PARTITION_TABLE_MAX_ENTRIES        16U
#define FLASH_PARTITION_TABLE_CRC_OFFSET         24U
#define FLASH_PARTITION_TABLE_COPY_SIZE          4096U
#define FLASH_PARTITION_TABLE_COPY_COUNT         2U
#define FLASH_PARTITION_TABLE_SIZE               \
    (FLASH_PARTITION_TABLE_COPY_SIZE * FLASH_PARTITION_TABLE_COPY_COUNT)

#define FLASH_PARTITION_FLAG_FLASHABLE           0x0001U
#define FLASH_PARTITION_FLAG_PRESERVE            0x0004U
#define FLASH_PARTITION_FLAG_BOOTABLE            0x0008U

#define FLASH_PARTITION_TYPE_BOOTLOADER          1U
#define FLASH_PARTITION_TYPE_METADATA            2U
#define FLASH_PARTITION_TYPE_APP                 3U
#define FLASH_PARTITION_TYPE_DATA                4U

#define FLASH_PARTITION_SUBTYPE_NONE             0U
#define FLASH_PARTITION_SUBTYPE_TABLE            1U
#define FLASH_PARTITION_SUBTYPE_FACTORY          2U
#define FLASH_PARTITION_SUBTYPE_LOGO             3U

struct flash_partition
{
    char name[16];
    uint8_t type;
    uint8_t subtype;
    uint16_t flags;
    uint32_t offset;
    uint32_t size;
    uint32_t load_address;
};

struct flash_partition_table
{
    uint32_t priority;
    uint32_t flash_size;
    uint16_t count;
    struct flash_partition entries[FLASH_PARTITION_TABLE_MAX_ENTRIES];
};

int flash_partition_table_load(struct flash_partition_table *table,
                               uint32_t dram_base, uint32_t dram_size);
int flash_partition_application_valid(const struct flash_partition *partition,
                                      uint32_t dram_base,
                                      uint32_t dram_size);
const struct flash_partition *flash_partition_find_bootable_app(
    const struct flash_partition_table *table);
const struct flash_partition *flash_partition_find_subtype(
    const struct flash_partition_table *table, uint8_t subtype);

#endif /* _FLASH_PARTITION_H_ */
