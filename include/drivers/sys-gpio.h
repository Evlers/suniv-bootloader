/*
 * Copyright (c) 2024-2026 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-03-10     Evlers       first implementation
 */

#ifndef _SYS_GPIO_H_
#define _SYS_GPIO_H_

#include <stdint.h>

/* IO default function */
#define IO_INPUT         (0x00)
#define IO_OUTPUT        (0x01)
#define IO_DISABLE       (0x07)

#define IO_FUN_1         (0x02)
#define IO_FUN_2         (0x03)
#define IO_FUN_3         (0x04)
#define IO_FUN_4         (0x05)
#define IO_FUN_5         (0x06)

enum gpio_port
{
    GPIO_PORT_A = 0,
    GPIO_PORT_B,
    GPIO_PORT_C,
    GPIO_PORT_D,
    GPIO_PORT_E,
    GPIO_PORT_F,
    GPIO_PORT_NUM,
};

enum gpio_pin
{
    GPIO_PIN_0 = 0,
    GPIO_PIN_1,
    GPIO_PIN_2,
    GPIO_PIN_3,
    GPIO_PIN_4,
    GPIO_PIN_5,
    GPIO_PIN_6,
    GPIO_PIN_7,
    GPIO_PIN_8,
    GPIO_PIN_9,
    GPIO_PIN_10,
    GPIO_PIN_11,
    GPIO_PIN_12,
    GPIO_PIN_13,
    GPIO_PIN_14,
    GPIO_PIN_15,
    GPIO_PIN_16,
    GPIO_PIN_17,
    GPIO_PIN_18,
    GPIO_PIN_19,
    GPIO_PIN_20,
    GPIO_PIN_21,
    GPIO_PIN_22,
    GPIO_PIN_23,
    GPIO_PIN_NUM,
};

void sys_gpio_func_sel(enum gpio_port port, enum gpio_pin pin, uint8_t func);
void sys_gpio_set_value(enum gpio_port port, enum gpio_pin pin, uint8_t value);
void sys_gpio_set_pull(enum gpio_port port, enum gpio_pin pin, uint8_t pull);
void sys_gpio_set_drive(enum gpio_port port, enum gpio_pin pin, uint8_t drive);

#endif /* _SYS_GPIO_H_ */
