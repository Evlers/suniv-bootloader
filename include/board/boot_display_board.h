/*
 * Copyright (c) Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-08-10     Evlers       define the default boot display board profile
 */

#ifndef _BOOT_DISPLAY_BOARD_H_
#define _BOOT_DISPLAY_BOARD_H_

#include "sys-gpio.h"

/* Optional three-wire panel command interface. */
#define BOOT_PANEL_CS_PORT              GPIO_PORT_E
#define BOOT_PANEL_CS_PIN               GPIO_PIN_11
#define BOOT_PANEL_SCK_PORT             GPIO_PORT_A
#define BOOT_PANEL_SCK_PIN              GPIO_PIN_2
#define BOOT_PANEL_SDA_PORT             GPIO_PORT_A
#define BOOT_PANEL_SDA_PIN              GPIO_PIN_1

/* RGB565 uses 16 data signals plus timing signals on port D. */
#define BOOT_LCD_RGB16_PORT              GPIO_PORT_D
#define BOOT_LCD_RGB16_FIRST_PIN_0       GPIO_PIN_1
#define BOOT_LCD_RGB16_LAST_PIN_0        GPIO_PIN_11
#define BOOT_LCD_RGB16_FIRST_PIN_1       GPIO_PIN_13
#define BOOT_LCD_RGB16_LAST_PIN_1        GPIO_PIN_21
#define BOOT_LCD_RGB16_FUNCTION          IO_FUN_1

/* RGB888 adds the six low color bits on PE0-PE5. */
#define BOOT_LCD_RGB24_MAIN_PORT         GPIO_PORT_D
#define BOOT_LCD_RGB24_MAIN_FIRST_PIN    GPIO_PIN_0
#define BOOT_LCD_RGB24_MAIN_LAST_PIN     GPIO_PIN_21
#define BOOT_LCD_RGB24_MAIN_FUNCTION     IO_FUN_1
#define BOOT_LCD_RGB24_EXTRA_PORT        GPIO_PORT_E
#define BOOT_LCD_RGB24_EXTRA_FIRST_PIN   GPIO_PIN_0
#define BOOT_LCD_RGB24_EXTRA_LAST_PIN    GPIO_PIN_5
#define BOOT_LCD_RGB24_EXTRA_FUNCTION    IO_FUN_2

#define BOOT_LCD_RGB_DRIVE               3U

/* LCD_PWM is PWM1 on PE6 and drives an active-low backlight enable. */
#define BOOT_BACKLIGHT_PORT             GPIO_PORT_E
#define BOOT_BACKLIGHT_PIN              GPIO_PIN_6
#define BOOT_BACKLIGHT_FUNCTION         IO_FUN_2
#define BOOT_BACKLIGHT_PWM_CHANNEL      1U
#define BOOT_BACKLIGHT_ACTIVE_LOW       1U
#define BOOT_BACKLIGHT_PERIOD_TICKS     10U

#endif /* _BOOT_DISPLAY_BOARD_H_ */
