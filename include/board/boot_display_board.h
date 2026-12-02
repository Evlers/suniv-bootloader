/*
 * Copyright (c) Evlers
 *
 * SPDX-License-Identifier: MIT
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-08-10     Evlers       define the default boot display board profile
 */

#ifndef _BOOT_DISPLAY_BOARD_H_
#define _BOOT_DISPLAY_BOARD_H_

#include "hal_gpio.h"

/* Optional three-wire panel command interface. */
#define BOOT_PANEL_CS_PORT              HAL_GPIO_PORT_E
#define BOOT_PANEL_CS_PIN               11U
#define BOOT_PANEL_SCK_PORT             HAL_GPIO_PORT_A
#define BOOT_PANEL_SCK_PIN              2U
#define BOOT_PANEL_SDA_PORT             HAL_GPIO_PORT_A
#define BOOT_PANEL_SDA_PIN              1U

/* RGB565 uses 16 data signals plus timing signals on port D. */
#define BOOT_LCD_RGB16_PORT              HAL_GPIO_PORT_D
#define BOOT_LCD_RGB16_FIRST_PIN_0       1U
#define BOOT_LCD_RGB16_LAST_PIN_0        11U
#define BOOT_LCD_RGB16_FIRST_PIN_1       13U
#define BOOT_LCD_RGB16_LAST_PIN_1        21U
#define BOOT_LCD_RGB16_FUNCTION          HAL_GPIO_FUNCTION_2

/* RGB888 adds the six low color bits on PE0-PE5. */
#define BOOT_LCD_RGB24_MAIN_PORT         HAL_GPIO_PORT_D
#define BOOT_LCD_RGB24_MAIN_FIRST_PIN    0U
#define BOOT_LCD_RGB24_MAIN_LAST_PIN     21U
#define BOOT_LCD_RGB24_MAIN_FUNCTION     HAL_GPIO_FUNCTION_2
#define BOOT_LCD_RGB24_EXTRA_PORT        HAL_GPIO_PORT_E
#define BOOT_LCD_RGB24_EXTRA_FIRST_PIN   0U
#define BOOT_LCD_RGB24_EXTRA_LAST_PIN    5U
#define BOOT_LCD_RGB24_EXTRA_FUNCTION    HAL_GPIO_FUNCTION_3

#define BOOT_LCD_RGB_DRIVE               3U

/* LCD_PWM is PWM1 on PE6 and drives an active-low backlight enable. */
#define BOOT_BACKLIGHT_PORT             HAL_GPIO_PORT_E
#define BOOT_BACKLIGHT_PIN              6U
#define BOOT_BACKLIGHT_FUNCTION         HAL_GPIO_FUNCTION_3
#define BOOT_BACKLIGHT_PWM_CHANNEL      1U
#define BOOT_BACKLIGHT_ACTIVE_LOW       1U
#define BOOT_BACKLIGHT_PERIOD_TICKS     10U

#endif /* _BOOT_DISPLAY_BOARD_H_ */
