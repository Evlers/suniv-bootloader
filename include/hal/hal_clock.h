/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BOOT_HAL_CLOCK_H
#define BOOT_HAL_CLOCK_H

#include <stdint.h>
#include "hal_common.h"

struct hal_clock_config
{
    uint32_t cpu_hz;
    uint32_t video_pll_hz;
    uint32_t oscillator_hz;
    uint32_t timeout_cycles;
};

int hal_clock_init(const struct hal_clock_config *config);
uint32_t hal_clock_video_pll_hz(uint32_t oscillator_hz);

#endif /* BOOT_HAL_CLOCK_H */
