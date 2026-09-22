/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#include "hal_gpio.h"
#include "hal_mmio.h"

#define SUNIV_GPIO_BASE            0x01C20800U
#define SUNIV_GPIO_PORT_STRIDE     0x24U
#define SUNIV_GPIO_CFG_OFFSET      0x00U
#define SUNIV_GPIO_DATA_OFFSET     0x10U
#define SUNIV_GPIO_DRIVE_OFFSET    0x14U
#define SUNIV_GPIO_PULL_OFFSET     0x1CU

static int gpio_pin_valid(const struct hal_gpio_pin *pin)
{
    return pin != NULL && pin->port < HAL_GPIO_PORT_COUNT && pin->pin < 32U;
}

static uintptr_t gpio_port_register(const struct hal_gpio_pin *pin,
                                    uint32_t offset)
{
    return SUNIV_GPIO_BASE + (uintptr_t)pin->port * SUNIV_GPIO_PORT_STRIDE +
           offset;
}

int hal_gpio_configure(const struct hal_gpio_pin *config)
{
    uintptr_t address;
    uint32_t shift;

    if (!gpio_pin_valid(config) || config->function > HAL_GPIO_DISABLED ||
        config->pull > HAL_GPIO_PULL_DOWN || config->drive > 3U)
        return HAL_INVALID;

    address = gpio_port_register(config, SUNIV_GPIO_CFG_OFFSET) +
              (config->pin / 8U) * sizeof(uint32_t);
    shift = (config->pin % 8U) * 4U;
    hal_mmio_update_bits(address, 0x7U << shift,
                         (uint32_t)config->function << shift);

    address = gpio_port_register(config, SUNIV_GPIO_PULL_OFFSET) +
              (config->pin / 16U) * sizeof(uint32_t);
    shift = (config->pin % 16U) * 2U;
    hal_mmio_update_bits(address, 0x3U << shift,
                         (uint32_t)config->pull << shift);

    address = gpio_port_register(config, SUNIV_GPIO_DRIVE_OFFSET) +
              (config->pin / 16U) * sizeof(uint32_t);
    hal_mmio_update_bits(address, 0x3U << shift,
                         (uint32_t)config->drive << shift);
    return HAL_OK;
}

int hal_gpio_write(const struct hal_gpio_pin *pin, uint8_t value)
{
    uintptr_t address;

    if (!gpio_pin_valid(pin))
        return HAL_INVALID;

    address = gpio_port_register(pin, SUNIV_GPIO_DATA_OFFSET);
    hal_mmio_update_bits(address, 1U << pin->pin,
                         value ? 1U << pin->pin : 0U);
    return HAL_OK;
}

int hal_gpio_read(const struct hal_gpio_pin *pin, uint8_t *value)
{
    if (!gpio_pin_valid(pin) || value == NULL)
        return HAL_INVALID;

    *value = (hal_mmio_read32(gpio_port_register(pin, SUNIV_GPIO_DATA_OFFSET)) >>
              pin->pin) & 1U;
    return HAL_OK;
}
