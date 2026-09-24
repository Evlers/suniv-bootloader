/*
 * Copyright (c) 2026 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-08-13     Evlers       first implementation
 */

#include <stddef.h>
#include <stdint.h>
#include <kservice.h>
#include "image.h"
#include "flash_partition.h"

#define PARTITION_HEADER_RESERVED_OFFSET  28U
#define PARTITION_ENTRY_RESERVED_OFFSET   32U

static uint16_t read_le16(const uint8_t *data)
{
    return (uint16_t)data[0] | ((uint16_t)data[1] << 8);
}

static uint32_t read_le32(const uint8_t *data)
{
    return (uint32_t)data[0] | ((uint32_t)data[1] << 8) |
           ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24);
}

static uint32_t crc32_update(uint32_t crc, const uint8_t *data, uint32_t size)
{
    uint32_t index;
    uint32_t bit;

    for (index = 0; index < size; index++)
    {
        crc ^= data[index];
        for (bit = 0; bit < 8U; bit++)
            crc = (crc >> 1) ^ (0xEDB88320U & (0U - (crc & 1U)));
    }
    return crc;
}

static int partition_name_valid(const uint8_t *name)
{
    uint32_t index;

    for (index = 0; index < 16U; index++)
    {
        if (name[index] == '\0')
            return index != 0U;
    }
    return 0;
}

static int partition_names_equal(const char *left, const char *right)
{
    uint32_t index;

    for (index = 0U; index < 16U; index++)
    {
        if (left[index] != right[index])
            return 0;
        if (left[index] == '\0')
            return 1;
    }
    return 1;
}

int flash_partition_application_valid(const struct flash_partition *partition,
                                      uint32_t dram_base,
                                      uint32_t dram_size)
{
    /* Keep every range check in subtraction form. This validates the complete
     * destination capacity without allowing a wrapped end address to appear
     * inside DRAM.
     */
    if (partition == NULL || partition->size == 0U || dram_size == 0U ||
        dram_base > UINT32_MAX - dram_size ||
        partition->load_address < dram_base ||
        (partition->load_address & 3U) != 0U ||
        partition->size > dram_size ||
        partition->load_address > dram_base + dram_size - partition->size)
        return 0;
    return 1;
}

static int partition_table_validate_entries(struct flash_partition_table *table,
                                            uint32_t dram_base,
                                            uint32_t dram_size)
{
    uint32_t index;
    uint32_t other;
    uint32_t end;
    uint32_t other_end;
    uint32_t bootable_count = 0U;
    uint32_t table_count = 0U;
    uint32_t bootloader_count = 0U;
    uint32_t logo_count = 0U;

    /* A valid table describes one complete boot contract: exactly one
     * Bootloader at offset zero, one bootable Application, one table metadata
     * entry, and at most one Boot Logo. Other entries may be ordinary data.
     */
    for (index = 0; index < table->count; index++)
    {
        struct flash_partition *entry = &table->entries[index];

        if (entry->size == 0U || entry->size > table->flash_size ||
            entry->offset > table->flash_size - entry->size)
            return -1;

        if (entry->type < FLASH_PARTITION_TYPE_BOOTLOADER ||
            entry->type > FLASH_PARTITION_TYPE_DATA ||
            (entry->flags & ~(FLASH_PARTITION_FLAG_FLASHABLE |
                              FLASH_PARTITION_FLAG_PRESERVE |
                              FLASH_PARTITION_FLAG_BOOTABLE)) != 0U)
            return -1;

        if (entry->type == FLASH_PARTITION_TYPE_BOOTLOADER)
        {
            if (entry->offset != 0U)
                return -1;
            bootloader_count++;
        }

        if ((entry->flags & FLASH_PARTITION_FLAG_BOOTABLE) != 0U)
        {
            if (entry->type != FLASH_PARTITION_TYPE_APP ||
                !flash_partition_application_valid(entry, dram_base,
                                                   dram_size))
                return -1;
            bootable_count++;
        }

        if (entry->subtype == FLASH_PARTITION_SUBTYPE_TABLE)
        {
            if (entry->type != FLASH_PARTITION_TYPE_METADATA ||
                entry->offset != FLASH_PARTITION_TABLE_OFFSET ||
                entry->size != FLASH_PARTITION_TABLE_SIZE)
                return -1;
            table_count++;
        }

        if (entry->subtype == FLASH_PARTITION_SUBTYPE_LOGO)
        {
            if (entry->type != FLASH_PARTITION_TYPE_DATA)
                return -1;
            logo_count++;
        }

        end = entry->offset + entry->size;
        /* Names identify flash targets, so duplicates are ambiguous even when
         * their byte ranges differ. Pairwise checking also rejects every form
         * of partition overlap; entry-count limits keep this bounded.
         */
        for (other = index + 1U; other < table->count; other++)
        {
            if (partition_names_equal(entry->name,
                                      table->entries[other].name))
                return -1;
            other_end = table->entries[other].offset + table->entries[other].size;
            if (entry->offset < other_end && table->entries[other].offset < end)
                return -1;
        }
    }

    return (bootloader_count == 1U && bootable_count == 1U &&
            table_count == 1U && logo_count <= 1U) ? 0 : -1;
}

static int partition_table_read_copy(uint32_t address,
                                     struct flash_partition_table *table,
                                     uint32_t dram_base,
                                     uint32_t dram_size)
{
    uint8_t header[FLASH_PARTITION_TABLE_HEADER_SIZE];
    uint8_t raw_entry[FLASH_PARTITION_TABLE_ENTRY_SIZE];
    uint32_t stored_crc;
    uint32_t calculated_crc;
    uint32_t table_size;
    uint32_t index;

    if (nor_flash_read(address, header, sizeof(header)) != 0)
        return -1;
    if (read_le32(header) != FLASH_PARTITION_TABLE_MAGIC ||
        read_le16(header + 4U) != FLASH_PARTITION_TABLE_VERSION ||
        read_le16(header + 6U) != FLASH_PARTITION_TABLE_HEADER_SIZE ||
        read_le16(header + 14U) != FLASH_PARTITION_TABLE_ENTRY_SIZE)
        return -1;

    table->priority = read_le32(header + 8U);
    table->count = read_le16(header + 12U);
    table->flash_size = read_le32(header + 16U);
    table_size = read_le32(header + 20U);
    stored_crc = read_le32(header + FLASH_PARTITION_TABLE_CRC_OFFSET);
    if (table->count == 0U ||
        table->count > FLASH_PARTITION_TABLE_MAX_ENTRIES ||
        table->flash_size == 0U ||
        table_size != FLASH_PARTITION_TABLE_HEADER_SIZE +
                      table->count * FLASH_PARTITION_TABLE_ENTRY_SIZE ||
        table_size > FLASH_PARTITION_TABLE_COPY_SIZE ||
        read_le32(header + PARTITION_HEADER_RESERVED_OFFSET) != 0U)
        return -1;

    /* The CRC covers the serialized header and entries with its own field
     * treated as zero, matching the image generated by the product tool.
     */
    header[FLASH_PARTITION_TABLE_CRC_OFFSET + 0U] = 0U;
    header[FLASH_PARTITION_TABLE_CRC_OFFSET + 1U] = 0U;
    header[FLASH_PARTITION_TABLE_CRC_OFFSET + 2U] = 0U;
    header[FLASH_PARTITION_TABLE_CRC_OFFSET + 3U] = 0U;
    calculated_crc = crc32_update(0xFFFFFFFFU, header, sizeof(header));

    for (index = 0; index < table->count; index++)
    {
        struct flash_partition *entry = &table->entries[index];
        uint32_t reserved;

        if (nor_flash_read(address + FLASH_PARTITION_TABLE_HEADER_SIZE +
                           index * FLASH_PARTITION_TABLE_ENTRY_SIZE,
                           raw_entry, sizeof(raw_entry)) != 0)
            return -1;
        calculated_crc = crc32_update(calculated_crc, raw_entry, sizeof(raw_entry));
        if (!partition_name_valid(raw_entry))
            return -1;

        for (reserved = PARTITION_ENTRY_RESERVED_OFFSET;
             reserved < FLASH_PARTITION_TABLE_ENTRY_SIZE; reserved++)
        {
            if (raw_entry[reserved] != 0U)
                return -1;
        }

        for (reserved = 0U; reserved < sizeof(entry->name); reserved++)
            entry->name[reserved] = (char)raw_entry[reserved];
        entry->type = raw_entry[16U];
        entry->subtype = raw_entry[17U];
        entry->flags = read_le16(raw_entry + 18U);
        entry->offset = read_le32(raw_entry + 20U);
        entry->size = read_le32(raw_entry + 24U);
        entry->load_address = read_le32(raw_entry + 28U);
    }

    if ((calculated_crc ^ 0xFFFFFFFFU) != stored_crc)
        return -1;
    return partition_table_validate_entries(table, dram_base, dram_size);
}

int flash_partition_table_load(struct flash_partition_table *table,
                               uint32_t dram_base, uint32_t dram_size)
{
    struct flash_partition_table candidate;
    uint32_t copy;
    int found = 0;

    /* Copies are independently CRC-checked. Selecting the highest valid
     * priority makes an interrupted table update recoverable without special
     * casing which physical slot contains the previous version.
     */
    for (copy = 0U; copy < FLASH_PARTITION_TABLE_COPY_COUNT; copy++)
    {
        if (partition_table_read_copy(
                FLASH_PARTITION_TABLE_OFFSET +
                copy * FLASH_PARTITION_TABLE_COPY_SIZE,
                &candidate, dram_base, dram_size) == 0 &&
            (!found || candidate.priority > table->priority))
        {
            *table = candidate;
            found = 1;
        }
    }

    if (!found)
    {
        kprintf("No valid flash partition table copy\r\n");
        return -1;
    }
    kprintf("Flash partition table: priority %u, %u entries\r\n",
            table->priority, table->count);
    return 0;
}

const struct flash_partition *flash_partition_find_bootable_app(
    const struct flash_partition_table *table)
{
    uint32_t index;

    for (index = 0U; index < table->count; index++)
    {
        if ((table->entries[index].flags & FLASH_PARTITION_FLAG_BOOTABLE) != 0U)
            return &table->entries[index];
    }
    return NULL;
}

const struct flash_partition *flash_partition_find_subtype(
    const struct flash_partition_table *table, uint8_t subtype)
{
    uint32_t index;

    for (index = 0U; index < table->count; index++)
    {
        if (table->entries[index].subtype == subtype)
            return &table->entries[index];
    }
    return NULL;
}
