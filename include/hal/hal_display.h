/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BOOT_HAL_DISPLAY_H
#define BOOT_HAL_DISPLAY_H

#include <stdint.h>

int hal_display_show_boot_logo(uint32_t flash_offset,
                               uint32_t partition_size);

#endif /* BOOT_HAL_DISPLAY_H */
