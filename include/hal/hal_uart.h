/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BOOT_HAL_UART_H
#define BOOT_HAL_UART_H

#include <stddef.h>
#include <stdint.h>
#include "hal_common.h"
#include "hal_gpio.h"

struct hal_uart_config
{
    uint8_t instance;
    uint32_t input_clock_hz;
    uint32_t baud_rate;
    uint32_t timeout_cycles;
    struct hal_gpio_pin tx_pin;
    struct hal_gpio_pin rx_pin;
};

struct hal_uart
{
    uintptr_t base;
    uint32_t timeout_cycles;
    uint8_t instance;
    uint8_t initialized;
};

int hal_uart_init(struct hal_uart *uart, const struct hal_uart_config *config);
int hal_uart_write(struct hal_uart *uart, const void *data, size_t size);
int hal_uart_wait_tx_done(struct hal_uart *uart);

#endif /* BOOT_HAL_UART_H */
