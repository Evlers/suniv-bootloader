/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BOOT_HAL_COMMON_H
#define BOOT_HAL_COMMON_H

#include <stddef.h>
#include <stdint.h>

enum hal_status
{
    HAL_OK = 0,
    HAL_ERROR = -1,
    HAL_INVALID = -2,
    HAL_TIMEOUT = -3,
};

#endif /* BOOT_HAL_COMMON_H */
