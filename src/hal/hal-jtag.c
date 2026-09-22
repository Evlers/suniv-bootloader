/*
 * hal-jtag.c
 *
 * Copyright(c) 2007-2023 Jianjun Jiang <8192542@qq.com>
 * Modifications Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 *
 * Derived from the xboot SUNIV JTAG pin setup and refactored to use the
 * runtime-configurable GPIO HAL.
 * See LICENSES/xboot-MIT.txt for the complete upstream license notice.
 */

#include "hal_gpio.h"

void hal_jtag_init(void)
{
    struct hal_gpio_pin pin = HAL_GPIO_PIN(
        HAL_GPIO_PORT_F, 0U, HAL_GPIO_FUNCTION_3, HAL_GPIO_PULL_NONE, 0U);

    (void)hal_gpio_configure(&pin);
    pin.pin = 1U;
    (void)hal_gpio_configure(&pin);
    pin.pin = 3U;
    (void)hal_gpio_configure(&pin);
    pin.pin = 5U;
    (void)hal_gpio_configure(&pin);
}
