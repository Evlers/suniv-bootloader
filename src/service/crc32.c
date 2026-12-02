/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#include "crc32.h"

uint32_t crc32_update(uint32_t crc, const uint8_t *data, uint32_t size)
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

uint32_t crc32_calculate(const uint8_t *data, uint32_t size)
{
    return crc32_update(0xFFFFFFFFU, data, size) ^ 0xFFFFFFFFU;
}
