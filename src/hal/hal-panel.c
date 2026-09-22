/*
 * Copyright (c) Evlers
 *
 * SPDX-License-Identifier: MIT
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-07-28     Evlers       first implementation
 */

#include <stdint.h>
#include "hal_panel.h"

#ifdef CONFIG_BOOT_LCD_PANEL_ST7701S

#include "hal_gpio.h"
#include "boot_display_board.h"
#include "st7701s_sequence.h"

static void delay_ms(uint32_t milliseconds)
{
    volatile uint32_t loops;

    while (milliseconds--)
    {
        loops = (CONFIG_BOOT_CPU_FREQ / 1000U) / 8U;
        while (loops--)
            __asm__ volatile("nop");
    }
}

static void panel_write_byte(uint8_t value)
{
    int bit;

    for (bit = 0; bit < 8; bit++)
    {
        struct hal_gpio_pin sda = { BOOT_PANEL_SDA_PORT, BOOT_PANEL_SDA_PIN };
        struct hal_gpio_pin sck = { BOOT_PANEL_SCK_PORT, BOOT_PANEL_SCK_PIN };
        hal_gpio_write(&sda, (value & 0x80U) != 0U);
        value <<= 1;
        hal_gpio_write(&sck, 0U);
        __asm__ volatile("nop\nnop\nnop\n");
        hal_gpio_write(&sck, 1U);
        __asm__ volatile("nop\nnop\nnop\n");
    }
}

static void panel_write(uint8_t value, uint8_t is_data)
{
    struct hal_gpio_pin cs = { BOOT_PANEL_CS_PORT, BOOT_PANEL_CS_PIN };
    struct hal_gpio_pin sda = { BOOT_PANEL_SDA_PORT, BOOT_PANEL_SDA_PIN };
    struct hal_gpio_pin sck = { BOOT_PANEL_SCK_PORT, BOOT_PANEL_SCK_PIN };

    hal_gpio_write(&cs, 0U);
    hal_gpio_write(&sda, is_data != 0U);
    hal_gpio_write(&sck, 0U);
    __asm__ volatile("nop\nnop\nnop\n");
    hal_gpio_write(&sck, 1U);
    panel_write_byte(value);
    hal_gpio_write(&cs, 1U);
}

static void st7701s_init(void)
{
    uint32_t entry;
    uint32_t data;

    struct hal_gpio_pin cs = HAL_GPIO_PIN(BOOT_PANEL_CS_PORT,
        BOOT_PANEL_CS_PIN, HAL_GPIO_OUTPUT, HAL_GPIO_PULL_UP, 1U);
    struct hal_gpio_pin sck = HAL_GPIO_PIN(BOOT_PANEL_SCK_PORT,
        BOOT_PANEL_SCK_PIN, HAL_GPIO_OUTPUT, HAL_GPIO_PULL_NONE, 1U);
    struct hal_gpio_pin sda = HAL_GPIO_PIN(BOOT_PANEL_SDA_PORT,
        BOOT_PANEL_SDA_PIN, HAL_GPIO_OUTPUT, HAL_GPIO_PULL_NONE, 1U);

    hal_gpio_configure(&cs);
    hal_gpio_configure(&sck);
    hal_gpio_configure(&sda);
    hal_gpio_write(&cs, 1U);
    hal_gpio_write(&sck, 0U);

    delay_ms(20);
    for (entry = 0; entry < ST7701S_SEQUENCE_COUNT; entry++)
    {
        panel_write(st7701s_sequence[entry].command, 0);
        for (data = 0; data < st7701s_sequence[entry].data_length; data++)
            panel_write(st7701s_sequence[entry].data[data], 1);
        if (st7701s_sequence[entry].delay_ms)
            delay_ms(st7701s_sequence[entry].delay_ms);
    }

    /* The serial pins may be shared by the application, so release them. */
    sda.function = HAL_GPIO_INPUT;
    sck.function = HAL_GPIO_INPUT;
    hal_gpio_configure(&sda);
    hal_gpio_configure(&sck);
}

#endif /* CONFIG_BOOT_LCD_PANEL_ST7701S */

void hal_panel_init(void)
{
#if defined(CONFIG_BOOT_LCD_PANEL_ST7701S)
    st7701s_init();
#elif defined(CONFIG_BOOT_LCD_PANEL_GENERIC_RGB)
    /* This panel type needs no Bootloader-side command sequence. */
#elif defined(CONFIG_BOOT_USING_LOGO)
#error "Select a Bootloader LCD panel initialization driver"
#endif
}
