/*
 * hal-spi.c
 *
 * Copyright(c) 2007-2023 Jianjun Jiang <8192542@qq.com>
 * Modifications Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 *
 * Derived from the xboot SUNIV SPI driver and refactored behind a runtime HAL.
 * See LICENSES/xboot-MIT.txt for the complete license notice.
 */

#include "hal_mmio.h"
#include "hal_spi.h"

#define SUNIV_CCU_BUS_GATE0        0x01C20060U
#define SUNIV_CCU_BUS_RESET0       0x01C202C0U
#define SUNIV_SPI_BASE             0x01C05000U
#define SUNIV_SPI_STRIDE           0x1000U
#define SUNIV_SPI_COUNT            2U

#define SPI_GCR                    0x04U
#define SPI_TCR                    0x08U
#define SPI_FCR                    0x18U
#define SPI_FSR                    0x1CU
#define SPI_CCR                    0x24U
#define SPI_MBC                    0x30U
#define SPI_MTC                    0x34U
#define SPI_BCC                    0x38U
#define SPI_TXD                    0x200U
#define SPI_RXD                    0x300U

#define SPI_GCR_SOFT_RESET         (1U << 31)
#define SPI_TCR_EXCHANGE           (1U << 31)
#define SPI_FIFO_DEPTH             64U

static int spi_wait_clear(struct hal_spi *spi, uintptr_t offset, uint32_t mask)
{
    uint32_t remaining = spi->timeout_cycles;

    while (hal_mmio_read32(spi->base + offset) & mask)
    {
        if (remaining-- == 0U)
            return HAL_TIMEOUT;
    }
    return HAL_OK;
}

static int spi_wait_rx(struct hal_spi *spi, size_t count)
{
    uint32_t remaining = spi->timeout_cycles;

    while ((hal_mmio_read32(spi->base + SPI_FSR) & 0xFFU) < count)
    {
        if (remaining-- == 0U)
            return HAL_TIMEOUT;
    }
    return HAL_OK;
}

static uint32_t spi_clock_control(const struct hal_spi_config *config)
{
    uint32_t divider;

    divider = (config->input_clock_hz + config->frequency_hz - 1U) /
              config->frequency_hz;
    if (divider < 2U)
        divider = 2U;
    if (divider <= 512U && (divider & 1U) == 0U)
        return 0x1000U | ((divider / 2U) - 1U);

    divider = 0U;
    while ((config->input_clock_hz >> divider) > config->frequency_hz &&
           divider < 15U)
        divider++;
    return divider;
}

int hal_spi_init(struct hal_spi *spi, const struct hal_spi_config *config)
{
    uint32_t gate_mask;

    if (spi == NULL || config == NULL ||
        config->instance >= SUNIV_SPI_COUNT || config->chip_select > 3U ||
        config->frequency_hz == 0U || config->input_clock_hz == 0U ||
        config->timeout_cycles == 0U)
        return HAL_INVALID;

    if (hal_gpio_configure(&config->clock_pin) != HAL_OK ||
        hal_gpio_configure(&config->mosi_pin) != HAL_OK ||
        hal_gpio_configure(&config->miso_pin) != HAL_OK ||
        hal_gpio_configure(&config->chip_select_pin) != HAL_OK)
        return HAL_INVALID;

    spi->base = SUNIV_SPI_BASE +
                (uintptr_t)config->instance * SUNIV_SPI_STRIDE;
    spi->timeout_cycles = config->timeout_cycles;
    spi->instance = config->instance;
    spi->chip_select = config->chip_select;
    spi->initialized = 0U;

    gate_mask = 1U << (20U + config->instance);
    hal_mmio_set_bits(SUNIV_CCU_BUS_RESET0, gate_mask);
    hal_mmio_set_bits(SUNIV_CCU_BUS_GATE0, gate_mask);
    hal_mmio_write32(spi->base + SPI_CCR, spi_clock_control(config));
    hal_mmio_set_bits(spi->base + SPI_GCR,
                      SPI_GCR_SOFT_RESET | (1U << 7) | (1U << 1) | 1U);
    if (spi_wait_clear(spi, SPI_GCR, SPI_GCR_SOFT_RESET) != HAL_OK)
        return HAL_TIMEOUT;

    hal_mmio_update_bits(spi->base + SPI_TCR, 0x3U | (1U << 2) | (1U << 6),
                         (config->mode & 0x3U) | (1U << 2) | (1U << 6));
    hal_mmio_set_bits(spi->base + SPI_FCR, (1U << 31) | (1U << 15));
    spi->initialized = 1U;
    return hal_spi_select(spi);
}

void hal_spi_deinit(struct hal_spi *spi)
{
    if (spi == NULL || !spi->initialized)
        return;
    hal_mmio_clear_bits(spi->base + SPI_GCR, (1U << 1) | 1U);
    spi->initialized = 0U;
}

int hal_spi_select(struct hal_spi *spi)
{
    if (spi == NULL || !spi->initialized)
        return HAL_INVALID;
    hal_mmio_update_bits(spi->base + SPI_TCR, (0x3U << 4) | (1U << 7),
                         (uint32_t)spi->chip_select << 4);
    return HAL_OK;
}

void hal_spi_deselect(struct hal_spi *spi)
{
    if (spi == NULL || !spi->initialized)
        return;
    hal_mmio_set_bits(spi->base + SPI_TCR, 1U << 7);
}

static int spi_exchange(struct hal_spi *spi, const uint8_t *tx,
                        uint8_t *rx, size_t size)
{
    size_t remaining = size;

    while (remaining != 0U)
    {
        size_t chunk = remaining > SPI_FIFO_DEPTH ? SPI_FIFO_DEPTH : remaining;
        size_t index;

        hal_mmio_write32(spi->base + SPI_MBC, chunk);
        hal_mmio_write32(spi->base + SPI_MTC, chunk);
        hal_mmio_write32(spi->base + SPI_BCC, chunk);
        for (index = 0; index < chunk; index++)
            hal_mmio_write8(spi->base + SPI_TXD, tx ? tx[index] : 0xFFU);

        hal_mmio_set_bits(spi->base + SPI_TCR, SPI_TCR_EXCHANGE);
        if (spi_wait_clear(spi, SPI_TCR, SPI_TCR_EXCHANGE) != HAL_OK ||
            spi_wait_rx(spi, chunk) != HAL_OK)
            return HAL_TIMEOUT;

        for (index = 0; index < chunk; index++)
        {
            uint8_t value = hal_mmio_read8(spi->base + SPI_RXD);
            if (rx)
                rx[index] = value;
        }
        if (tx)
            tx += chunk;
        if (rx)
            rx += chunk;
        remaining -= chunk;
    }
    return HAL_OK;
}

int hal_spi_transfer(struct hal_spi *spi, const void *tx_buffer,
                     size_t tx_size, void *rx_buffer, size_t rx_size)
{
    int status;

    if (spi == NULL || !spi->initialized ||
        (tx_buffer == NULL && tx_size != 0U) ||
        (rx_buffer == NULL && rx_size != 0U))
        return HAL_INVALID;

    status = spi_exchange(spi, tx_buffer, NULL, tx_size);
    if (status != HAL_OK)
        return status;
    return spi_exchange(spi, NULL, rx_buffer, rx_size);
}
