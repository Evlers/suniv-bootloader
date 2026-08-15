/*
 * Copyright (c) Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-07-28     Evlers       first implementation
 */

#include <stdint.h>
#include "sys-panel.h"

#ifdef CONFIG_BOOT_LCD_PANEL_ST7701S

#include "sys-gpio.h"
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
        sys_gpio_set_value(BOOT_PANEL_SDA_PORT, BOOT_PANEL_SDA_PIN,
                           (value & 0x80U) != 0U);
        value <<= 1;
        sys_gpio_set_value(BOOT_PANEL_SCK_PORT, BOOT_PANEL_SCK_PIN, 0);
        __asm__ volatile("nop\nnop\nnop\n");
        sys_gpio_set_value(BOOT_PANEL_SCK_PORT, BOOT_PANEL_SCK_PIN, 1);
        __asm__ volatile("nop\nnop\nnop\n");
    }
}

static void panel_write(uint8_t value, uint8_t is_data)
{
    sys_gpio_set_value(BOOT_PANEL_CS_PORT, BOOT_PANEL_CS_PIN, 0);
    sys_gpio_set_value(BOOT_PANEL_SDA_PORT, BOOT_PANEL_SDA_PIN,
                       is_data != 0U);
    sys_gpio_set_value(BOOT_PANEL_SCK_PORT, BOOT_PANEL_SCK_PIN, 0);
    __asm__ volatile("nop\nnop\nnop\n");
    sys_gpio_set_value(BOOT_PANEL_SCK_PORT, BOOT_PANEL_SCK_PIN, 1);
    panel_write_byte(value);
    sys_gpio_set_value(BOOT_PANEL_CS_PORT, BOOT_PANEL_CS_PIN, 1);
}

static void st7701s_init(void)
{
    uint32_t entry;
    uint32_t data;

    sys_gpio_func_sel(BOOT_PANEL_CS_PORT, BOOT_PANEL_CS_PIN, IO_OUTPUT);
    sys_gpio_func_sel(BOOT_PANEL_SCK_PORT, BOOT_PANEL_SCK_PIN, IO_OUTPUT);
    sys_gpio_func_sel(BOOT_PANEL_SDA_PORT, BOOT_PANEL_SDA_PIN, IO_OUTPUT);
    sys_gpio_set_value(BOOT_PANEL_CS_PORT, BOOT_PANEL_CS_PIN, 1);
    sys_gpio_set_value(BOOT_PANEL_SCK_PORT, BOOT_PANEL_SCK_PIN, 0);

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
    sys_gpio_func_sel(BOOT_PANEL_SDA_PORT, BOOT_PANEL_SDA_PIN, IO_INPUT);
    sys_gpio_func_sel(BOOT_PANEL_SCK_PORT, BOOT_PANEL_SCK_PIN, IO_INPUT);
}

#endif /* CONFIG_BOOT_LCD_PANEL_ST7701S */

void sys_panel_init(void)
{
#if defined(CONFIG_BOOT_LCD_PANEL_ST7701S)
    st7701s_init();
#elif defined(CONFIG_BOOT_LCD_PANEL_GENERIC_RGB)
    /* This panel type needs no Bootloader-side command sequence. */
#elif defined(CONFIG_BOOT_USING_LOGO)
#error "Select a Bootloader LCD panel initialization driver"
#endif
}
