/*
 * Copyright (c) 2026 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-08-13     Evlers       first implementation
 */

#ifndef _FLASH_PARTITION_H_
#define _FLASH_PARTITION_H_

#include <stdint.h>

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
    struct flash_partition entries[FLASH_LAYOUT_TABLE_MAX_ENTRIES];
};

int flash_partition_table_load(struct flash_partition_table *table);
const struct flash_partition *flash_partition_find_bootable_app(
    const struct flash_partition_table *table);
const struct flash_partition *flash_partition_find_subtype(
    const struct flash_partition_table *table, uint8_t subtype);

#endif /* _FLASH_PARTITION_H_ */
