/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BOOT_HAL_PLATFORM_H
#define BOOT_HAL_PLATFORM_H

#include "hal_clock.h"
#include "hal_dram.h"
#include "hal_spi.h"
#include "hal_uart.h"

struct hal_platform_config
{
    struct hal_clock_config clock;
    struct hal_dram_config dram;
    struct hal_uart_config console;
    struct hal_spi_config boot_flash_spi;
};

const struct hal_platform_config *hal_platform_config_get(void);
uint32_t hal_platform_dram_size_mb(void);
void hal_platform_early_init(void);
void hal_platform_runtime_prepare(void);
int hal_platform_init(void);
struct hal_uart *hal_platform_console(void);
struct hal_spi *hal_platform_boot_spi(void);

#endif /* BOOT_HAL_PLATFORM_H */
