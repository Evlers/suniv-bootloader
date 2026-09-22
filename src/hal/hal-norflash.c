/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#include "hal_norflash.h"

#define NORFLASH_READ_COMMAND 0x03U
#define NORFLASH_3BYTE_ADDRESS_LIMIT 0x01000000U

int hal_norflash_init(struct hal_norflash *flash, struct hal_spi *spi)
{
    if (flash == NULL || spi == NULL || !spi->initialized)
        return HAL_INVALID;
    flash->spi = spi;
    return HAL_OK;
}

int hal_norflash_read(struct hal_norflash *flash, uint32_t address,
                      void *buffer, size_t size)
{
    uint8_t command[4];
    int status;

    if (flash == NULL || flash->spi == NULL ||
        (buffer == NULL && size != 0U) || address >= NORFLASH_3BYTE_ADDRESS_LIMIT ||
        size > NORFLASH_3BYTE_ADDRESS_LIMIT - address)
        return HAL_INVALID;

    command[0] = NORFLASH_READ_COMMAND;
    command[1] = (uint8_t)(address >> 16);
    command[2] = (uint8_t)(address >> 8);
    command[3] = (uint8_t)address;

    status = hal_spi_select(flash->spi);
    if (status == HAL_OK)
        status = hal_spi_transfer(flash->spi, command, sizeof(command),
                                  buffer, size);
    hal_spi_deselect(flash->spi);
    return status;
}
