/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BOOT_HAL_SPI_H
#define BOOT_HAL_SPI_H

#include <stddef.h>
#include <stdint.h>
#include "hal_common.h"
#include "hal_gpio.h"

struct hal_spi_config
{
    uint8_t instance;
    uint8_t chip_select;
    uint8_t mode;
    uint32_t input_clock_hz;
    uint32_t frequency_hz;
    uint32_t timeout_cycles;
    struct hal_gpio_pin clock_pin;
    struct hal_gpio_pin mosi_pin;
    struct hal_gpio_pin miso_pin;
    struct hal_gpio_pin chip_select_pin;
};

struct hal_spi
{
    uintptr_t base;
    uint32_t timeout_cycles;
    uint8_t instance;
    uint8_t chip_select;
    uint8_t initialized;
};

int hal_spi_init(struct hal_spi *spi, const struct hal_spi_config *config);
void hal_spi_deinit(struct hal_spi *spi);
int hal_spi_select(struct hal_spi *spi);
void hal_spi_deselect(struct hal_spi *spi);
int hal_spi_transfer(struct hal_spi *spi, const void *tx_buffer,
                     size_t tx_size, void *rx_buffer, size_t rx_size);

#endif /* BOOT_HAL_SPI_H */
