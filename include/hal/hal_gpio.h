/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BOOT_HAL_GPIO_H
#define BOOT_HAL_GPIO_H

#include <stdint.h>
#include "hal_common.h"

enum hal_gpio_port
{
    HAL_GPIO_PORT_A = 0,
    HAL_GPIO_PORT_B,
    HAL_GPIO_PORT_C,
    HAL_GPIO_PORT_D,
    HAL_GPIO_PORT_E,
    HAL_GPIO_PORT_F,
    HAL_GPIO_PORT_COUNT,
};

enum hal_gpio_function
{
    HAL_GPIO_INPUT = 0,
    HAL_GPIO_OUTPUT = 1,
    HAL_GPIO_FUNCTION_2 = 2,
    HAL_GPIO_FUNCTION_3 = 3,
    HAL_GPIO_FUNCTION_4 = 4,
    HAL_GPIO_FUNCTION_5 = 5,
    HAL_GPIO_FUNCTION_6 = 6,
    HAL_GPIO_DISABLED = 7,
};

enum hal_gpio_pull
{
    HAL_GPIO_PULL_NONE = 0,
    HAL_GPIO_PULL_UP = 1,
    HAL_GPIO_PULL_DOWN = 2,
};

struct hal_gpio_pin
{
    uint8_t port;
    uint8_t pin;
    uint8_t function;
    uint8_t pull;
    uint8_t drive;
};

int hal_gpio_configure(const struct hal_gpio_pin *config);
int hal_gpio_write(const struct hal_gpio_pin *pin, uint8_t value);
int hal_gpio_read(const struct hal_gpio_pin *pin, uint8_t *value);

#define HAL_GPIO_PIN(_port, _pin, _function, _pull, _drive) \
    { (_port), (_pin), (_function), (_pull), (_drive) }

#endif /* BOOT_HAL_GPIO_H */
