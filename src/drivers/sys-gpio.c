/*
 * Copyright (c) 2024-2026 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-03-10     Evlers       first implementation
 */

#include <stdint.h>
#include <kservice.h>
#include <compiler.h>
#include <io.h>
#include "sys-gpio.h"

#define readl(addr)                 (*(volatile unsigned int *)(addr))
#define writel(value,addr)          (*(volatile unsigned int *)(addr) = (value))

#define GPIO_BASE_ADDR              (0x01C20800)
#define GPIOn_CFG_ADDR(n)           (GPIO_BASE_ADDR + (n) * 0x24 + 0x00)
#define GPIOn_DAT_ADDR(n)           (GPIO_BASE_ADDR + (n) * 0x24 + 0x10)
#define GPIOn_DRV_ADDR(n)           (GPIO_BASE_ADDR + (n) * 0x24 + 0x14)
#define GPIOn_PUL_ADDR(n)           (GPIO_BASE_ADDR + (n) * 0x24 + 0x1C)

void sys_gpio_func_sel(enum gpio_port port, enum gpio_pin pin, uint8_t func)
{
    uint32_t addr;
    uint32_t offset;
    uint32_t data;

    if (func & 0xF8) return ;

    addr = GPIOn_CFG_ADDR(port) + (pin / 8) * 4;
    offset = (pin % 8) * 4;

    data = readl(addr);
    data &= ~(0x7 << offset);
    data |= func << offset;
    writel(data, addr);
}

void sys_gpio_set_value(enum gpio_port port, enum gpio_pin pin, uint8_t value)
{
    uint32_t data = readl(GPIOn_DAT_ADDR(port));

    if (value)
        data |= 1U << pin;
    else
        data &= ~(1U << pin);
    writel(data, GPIOn_DAT_ADDR(port));
}

void sys_gpio_set_pull(enum gpio_port port, enum gpio_pin pin, uint8_t pull)
{
    uint32_t addr = GPIOn_PUL_ADDR(port) + (pin / 16) * 4;
    uint32_t offset = (pin % 16) * 2;
    uint32_t data = readl(addr);

    data &= ~(3U << offset);
    data |= ((uint32_t)pull & 3U) << offset;
    writel(data, addr);
}

void sys_gpio_set_drive(enum gpio_port port, enum gpio_pin pin, uint8_t drive)
{
    uint32_t addr = GPIOn_DRV_ADDR(port) + (pin / 16) * 4;
    uint32_t offset = (pin % 16) * 2;
    uint32_t data = readl(addr);

    data &= ~(3U << offset);
    data |= ((uint32_t)drive & 3U) << offset;
    writel(data, addr);
}
