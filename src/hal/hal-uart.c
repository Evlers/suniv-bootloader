/*
 * hal-uart.c
 *
 * Copyright(c) 2007-2023 Jianjun Jiang <8192542@qq.com>
 * Modifications Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 *
 * Derived from the xboot SUNIV UART initialization sequence and refactored
 * behind a runtime-configurable HAL interface.
 * See LICENSES/xboot-MIT.txt for the complete upstream license notice.
 */

#include "hal_mmio.h"
#include "hal_uart.h"

#define SUNIV_CCU_BUS_GATE2       0x01C20068U
#define SUNIV_CCU_BUS_RESET3      0x01C202D0U
#define SUNIV_UART_BASE           0x01C25000U
#define SUNIV_UART_STRIDE         0x400U
#define SUNIV_UART_COUNT          3U

#define UART_RBR_THR_DLL          0x00U
#define UART_DLH_IER              0x04U
#define UART_IIR_FCR              0x08U
#define UART_LCR                  0x0CU
#define UART_MCR                  0x10U
#define UART_USR                  0x7CU

#define UART_LCR_DLAB             (1U << 7)
#define UART_USR_BUSY             (1U << 0)
#define UART_USR_TX_NOT_FULL      (1U << 1)
#define UART_USR_TX_EMPTY         (1U << 2)

static int uart_wait_for(struct hal_uart *uart, uint32_t mask,
                         uint32_t expected)
{
    uint32_t remaining = uart->timeout_cycles;

    while ((hal_mmio_read32(uart->base + UART_USR) & mask) != expected)
    {
        if (remaining-- == 0U)
            return HAL_TIMEOUT;
    }
    return HAL_OK;
}

int hal_uart_init(struct hal_uart *uart, const struct hal_uart_config *config)
{
    uint32_t divisor;
    uint32_t gate_mask;

    if (uart == NULL || config == NULL ||
        config->instance >= SUNIV_UART_COUNT || config->baud_rate == 0U ||
        config->input_clock_hz < config->baud_rate * 16U ||
        config->timeout_cycles == 0U)
        return HAL_INVALID;

    if (hal_gpio_configure(&config->tx_pin) != HAL_OK ||
        hal_gpio_configure(&config->rx_pin) != HAL_OK)
        return HAL_INVALID;

    uart->base = SUNIV_UART_BASE +
                 (uintptr_t)config->instance * SUNIV_UART_STRIDE;
    uart->instance = config->instance;
    uart->timeout_cycles = config->timeout_cycles;
    uart->initialized = 0U;

    gate_mask = 1U << (20U + config->instance);
    hal_mmio_set_bits(SUNIV_CCU_BUS_GATE2, gate_mask);
    hal_mmio_set_bits(SUNIV_CCU_BUS_RESET3, gate_mask);

    divisor = (config->input_clock_hz + config->baud_rate * 8U) /
              (config->baud_rate * 16U);
    if (divisor == 0U || divisor > 0xFFFFU)
        return HAL_INVALID;

    hal_mmio_write32(uart->base + UART_DLH_IER, 0U);
    hal_mmio_write32(uart->base + UART_IIR_FCR, 0xF7U);
    hal_mmio_write32(uart->base + UART_MCR, 0U);
    hal_mmio_set_bits(uart->base + UART_LCR, UART_LCR_DLAB);
    hal_mmio_write32(uart->base + UART_RBR_THR_DLL, divisor & 0xFFU);
    hal_mmio_write32(uart->base + UART_DLH_IER, divisor >> 8);
    hal_mmio_clear_bits(uart->base + UART_LCR, UART_LCR_DLAB);
    hal_mmio_update_bits(uart->base + UART_LCR, 0x1FU, 0x03U);
    uart->initialized = 1U;
    return HAL_OK;
}

int hal_uart_write(struct hal_uart *uart, const void *data, size_t size)
{
    const uint8_t *bytes = data;
    size_t index;

    if (uart == NULL || !uart->initialized || (data == NULL && size != 0U))
        return HAL_INVALID;

    for (index = 0; index < size; index++)
    {
        if (uart_wait_for(uart, UART_USR_TX_NOT_FULL,
                         UART_USR_TX_NOT_FULL) != HAL_OK)
            return HAL_TIMEOUT;
        hal_mmio_write32(uart->base + UART_RBR_THR_DLL, bytes[index]);
    }
    return HAL_OK;
}

int hal_uart_wait_tx_done(struct hal_uart *uart)
{
    int status;

    if (uart == NULL || !uart->initialized)
        return HAL_INVALID;

    status = uart_wait_for(uart, UART_USR_TX_EMPTY, UART_USR_TX_EMPTY);
    if (status != HAL_OK)
        return status;
    return uart_wait_for(uart, UART_USR_BUSY, 0U);
}
