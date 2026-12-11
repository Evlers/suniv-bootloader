/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BOOT_HAL_WATCHDOG_H
#define BOOT_HAL_WATCHDOG_H

#include <stdint.h>

/**
 * Arm the hardware watchdog with the first supported interval that covers
 * @p timeout_ms (1..16 s), in SoC-reset mode.
 */
void hal_watchdog_start(uint32_t timeout_ms);
void hal_watchdog_restart(void);
void hal_watchdog_disable(void);

#endif /* BOOT_HAL_WATCHDOG_H */
