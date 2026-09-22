/*
 * hal-display.c
 *
 * Copyright(c) 2007-2023 Jianjun Jiang <8192542@qq.com>
 * Modifications Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 *
 * The SUNIV DEBE/TCON initialization is derived from the xboot F1C100S
 * framebuffer driver. Display configuration and image handling are local
 * modifications. See LICENSES/xboot-MIT.txt for the upstream license notice.
 */

#include <stddef.h>
#include <stdint.h>
#include <kservice.h>
#include "hal_cache.h"
#include "hal_display.h"
#include "hal_gpio.h"
#include "hal_mmio.h"
#include "hal_panel.h"
#include "image.h"
#include "boot_display_board.h"

#ifdef CONFIG_BOOT_USING_LOGO

#if CONFIG_BOOT_LCD_BIT_DEPTH != 16
#error "Boot logo display currently requires CONFIG_BOOT_LCD_BIT_DEPTH=16"
#endif

#define CCU_BASE                    0x01C20000U
#define CCU_BUS_GATE1               (CCU_BASE + 0x064U)
#define CCU_DRAM_GATE               (CCU_BASE + 0x100U)
#define CCU_DEBE_CLK                (CCU_BASE + 0x104U)
#define CCU_DEFE_CLK                (CCU_BASE + 0x10CU)
#define CCU_TCON_CLK                (CCU_BASE + 0x118U)
#define CCU_BUS_RESET1              (CCU_BASE + 0x2C4U)

#define DEBE_BASE                   0x01E60000U
#define TCON_BASE                   0x01C0C000U
#define PWM_BASE                    0x01C21000U

#define BMP_HEADER_SIZE             66U
#define BMP_COMPRESSION_BITFIELDS   3U

static uint32_t boot_logo_x_offset(uint32_t width)
{
#if defined(CONFIG_BOOT_LOGO_ALIGN_H_LEFT)
    return 0U;
#elif defined(CONFIG_BOOT_LOGO_ALIGN_H_RIGHT)
    return CONFIG_BOOT_LCD_WIDTH - width;
#else
    return (CONFIG_BOOT_LCD_WIDTH - width) / 2U;
#endif
}

static uint32_t boot_logo_y_offset(uint32_t height)
{
#if defined(CONFIG_BOOT_LOGO_ALIGN_V_TOP)
    return 0U;
#elif defined(CONFIG_BOOT_LOGO_ALIGN_V_BOTTOM)
    return CONFIG_BOOT_LCD_HEIGHT - height;
#else
    return (CONFIG_BOOT_LCD_HEIGHT - height) / 2U;
#endif
}

#ifdef CONFIG_BOOT_LCD_RGB_ORDER
#define BOOT_FB_RGB_ORDER           0U
#else
#define BOOT_FB_RGB_ORDER           1U
#endif

static uint16_t read_le16(const uint8_t *data)
{
    return (uint16_t)data[0] | ((uint16_t)data[1] << 8);
}

static uint32_t read_le32(const uint8_t *data)
{
    return (uint32_t)data[0] | ((uint32_t)data[1] << 8) |
           ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24);
}

static void display_config_gpio_range(uint8_t port,
                                      uint8_t first,
                                      uint8_t last,
                                      uint8_t function)
{
    struct hal_gpio_pin config = HAL_GPIO_PIN(
        port, first, function, HAL_GPIO_PULL_NONE, BOOT_LCD_RGB_DRIVE);

    for (config.pin = first; config.pin <= last; config.pin++)
    {
        (void)hal_gpio_configure(&config);
    }
}

static void display_config_gpios(void)
{
#ifdef CONFIG_BOOT_LCD_RGB_GPIO_24BIT
    display_config_gpio_range(BOOT_LCD_RGB24_MAIN_PORT,
                              BOOT_LCD_RGB24_MAIN_FIRST_PIN,
                              BOOT_LCD_RGB24_MAIN_LAST_PIN,
                              BOOT_LCD_RGB24_MAIN_FUNCTION);
    display_config_gpio_range(BOOT_LCD_RGB24_EXTRA_PORT,
                              BOOT_LCD_RGB24_EXTRA_FIRST_PIN,
                              BOOT_LCD_RGB24_EXTRA_LAST_PIN,
                              BOOT_LCD_RGB24_EXTRA_FUNCTION);
#else
    display_config_gpio_range(BOOT_LCD_RGB16_PORT,
                              BOOT_LCD_RGB16_FIRST_PIN_0,
                              BOOT_LCD_RGB16_LAST_PIN_0,
                              BOOT_LCD_RGB16_FUNCTION);
    display_config_gpio_range(BOOT_LCD_RGB16_PORT,
                              BOOT_LCD_RGB16_FIRST_PIN_1,
                              BOOT_LCD_RGB16_LAST_PIN_1,
                              BOOT_LCD_RGB16_FUNCTION);
#endif
}

static void display_config_clocks(void)
{
    uint32_t value;

    value = hal_mmio_read32(CCU_BUS_GATE1) | (1U << 14) | (1U << 12) | (1U << 4);
    hal_mmio_write32(CCU_BUS_GATE1, value);
    hal_mmio_write32(CCU_DRAM_GATE, hal_mmio_read32(CCU_DRAM_GATE) | (1U << 26) | (1U << 24));

    value = hal_mmio_read32(CCU_BUS_RESET1) & ~((1U << 14) | (1U << 12) | (1U << 4));
    hal_mmio_write32(CCU_BUS_RESET1, value);
    value |= (1U << 14) | (1U << 12) | (1U << 4);
    hal_mmio_write32(CCU_BUS_RESET1, value);

    hal_mmio_write32(CCU_DEBE_CLK, (1U << 31) | (2U << 24));
    hal_mmio_write32(CCU_DEFE_CLK, (1U << 31) | (2U << 24));
    hal_mmio_write32(CCU_TCON_CLK, hal_mmio_read32(CCU_TCON_CLK) | (1U << 31));
}

static void display_config_debe(void)
{
    uint32_t offset;
    uint32_t size = ((CONFIG_BOOT_LCD_HEIGHT - 1U) << 16) |
                    (CONFIG_BOOT_LCD_WIDTH - 1U);

    for (offset = 0x800U; offset < 0x1000U; offset += 4U)
        hal_mmio_write32(DEBE_BASE + offset, 0);
    hal_mmio_write32(DEBE_BASE + 0x800U, 1U);
    hal_mmio_write32(DEBE_BASE + 0x804U, 0);
    hal_mmio_write32(DEBE_BASE + 0x808U, size);
    hal_mmio_write32(DEBE_BASE + 0x810U, size);
    hal_mmio_write32(DEBE_BASE + 0x820U, 0);
    hal_mmio_write32(DEBE_BASE + 0x840U, CONFIG_BOOT_LCD_WIDTH * 16U);
    hal_mmio_write32(DEBE_BASE + 0x850U, ((uint32_t)CONFIG_BOOT_FRAMEBUFFER_ADDR) << 3);
    hal_mmio_write32(DEBE_BASE + 0x890U, 0);
    hal_mmio_write32(DEBE_BASE + 0x8A0U, (0x05U << 8) | (BOOT_FB_RGB_ORDER << 2));
    hal_mmio_write32(DEBE_BASE + 0x870U, 1U);
    hal_mmio_write32(DEBE_BASE + 0x800U, 1U | (1U << 1) | (1U << 8));
}

static void display_config_tcon(void)
{
    uint32_t value;
    uint32_t back_porch;
    uint32_t total;

    hal_mmio_write32(TCON_BASE + 0x00U, 0);
    hal_mmio_write32(TCON_BASE + 0x04U, 0);
    value = CONFIG_BOOT_LCD_VSYNC_FRONT_PORCH + CONFIG_BOOT_LCD_VSYNC_BACK_PORCH +
            CONFIG_BOOT_LCD_VSYNC_PULSE_WIDTH;
    hal_mmio_write32(TCON_BASE + 0x40U, (1U << 31) | ((value & 0x1FU) << 4));
    value = CONFIG_BOOT_VIDEO_PLL_FREQ / CONFIG_BOOT_LCD_PIXEL_CLOCK_HZ;
    hal_mmio_write32(TCON_BASE + 0x44U, (0xFU << 28) | value);
    hal_mmio_write32(TCON_BASE + 0x48U, ((CONFIG_BOOT_LCD_WIDTH - 1U) << 16) |
                              (CONFIG_BOOT_LCD_HEIGHT - 1U));
    back_porch = CONFIG_BOOT_LCD_HSYNC_PULSE_WIDTH + CONFIG_BOOT_LCD_HSYNC_BACK_PORCH;
    total = CONFIG_BOOT_LCD_WIDTH + CONFIG_BOOT_LCD_HSYNC_FRONT_PORCH + back_porch;
    hal_mmio_write32(TCON_BASE + 0x4CU, ((total - 1U) << 16) | (back_porch - 1U));
    back_porch = CONFIG_BOOT_LCD_VSYNC_PULSE_WIDTH + CONFIG_BOOT_LCD_VSYNC_BACK_PORCH;
    total = CONFIG_BOOT_LCD_HEIGHT + CONFIG_BOOT_LCD_VSYNC_FRONT_PORCH + back_porch;
    hal_mmio_write32(TCON_BASE + 0x50U, ((total * 2U) << 16) | (back_porch - 1U));
    hal_mmio_write32(TCON_BASE + 0x54U, ((CONFIG_BOOT_LCD_HSYNC_PULSE_WIDTH - 1U) << 16) |
                              (CONFIG_BOOT_LCD_VSYNC_PULSE_WIDTH - 1U));
    hal_mmio_write32(TCON_BASE + 0x58U, 0);
    hal_mmio_write32(TCON_BASE + 0x60U, 0);
#ifdef CONFIG_BOOT_LCD_RGB_GPIO_24BIT
    hal_mmio_write32(TCON_BASE + 0x10U, 0);
#else
    for (value = 0; value < 6; value++)
        hal_mmio_write32(TCON_BASE + 0x14U + value * 4U, 0x11111111U);
    hal_mmio_write32(TCON_BASE + 0x2CU, 0x01010000U);
    hal_mmio_write32(TCON_BASE + 0x30U, 0x15151111U);
    hal_mmio_write32(TCON_BASE + 0x34U, 0x57575555U);
    hal_mmio_write32(TCON_BASE + 0x38U, 0x7F7F7777U);
    hal_mmio_write32(TCON_BASE + 0x10U, (1U << 31) | (5U << 4));
#endif

    value = 0;
#if CONFIG_BOOT_LCD_DCLK_PHASE == 1
    value |= 1U << 28;
#elif CONFIG_BOOT_LCD_DCLK_PHASE == 2
    value |= 2U << 28;
#endif
#ifdef CONFIG_BOOT_LCD_HSYNC_INVERT
    value |= 1U << 25;
#endif
#ifdef CONFIG_BOOT_LCD_VSYNC_INVERT
    value |= 1U << 24;
#endif
#ifdef CONFIG_BOOT_LCD_DEN_INVERT
    value |= 1U << 27;
#endif
#ifdef CONFIG_BOOT_LCD_CLK_INVERT
    value |= 1U << 26;
#endif
    hal_mmio_write32(TCON_BASE + 0x88U, value);
    hal_mmio_write32(TCON_BASE + 0x8CU, 0);
    hal_mmio_write32(TCON_BASE + 0x00U, 1U << 31);
}

static void display_enable_backlight(void)
{
    uint32_t control = hal_mmio_read32(PWM_BASE);
    uint32_t shift = BOOT_BACKLIGHT_PWM_CHANNEL * 15U;
    uint32_t period = BOOT_BACKLIGHT_PERIOD_TICKS;
    uint32_t duty = (period * CONFIG_BOOT_LOGO_BACKLIGHT_PERCENT + 50U) / 100U;

    struct hal_gpio_pin backlight = HAL_GPIO_PIN(
        BOOT_BACKLIGHT_PORT, BOOT_BACKLIGHT_PIN, BOOT_BACKLIGHT_FUNCTION,
        HAL_GPIO_PULL_NONE, BOOT_LCD_RGB_DRIVE);

    (void)hal_gpio_configure(&backlight);
    control &= ~(0x3FFFU << shift);
    if (BOOT_BACKLIGHT_ACTIVE_LOW)
        control |= 1U << (shift + 5U);
    hal_mmio_write32(PWM_BASE, control);
    hal_mmio_write32(PWM_BASE + 0x04U + BOOT_BACKLIGHT_PWM_CHANNEL * 4U,
            ((period - 1U) << 16) | duty);
    control |= (1U << (shift + 4U)) | (1U << (shift + 6U));
    hal_mmio_write32(PWM_BASE, control);
}

int hal_display_show_boot_logo(uint32_t flash_offset, uint32_t partition_size)
{
    uint8_t header[BMP_HEADER_SIZE];
    uint16_t *framebuffer = (uint16_t *)CONFIG_BOOT_FRAMEBUFFER_ADDR;
    uint32_t file_size;
    uint32_t pixel_offset;
    uint32_t width;
    int32_t height;
    uint32_t rows;
    uint32_t stride;
    uint32_t x_offset;
    uint32_t y_offset;
    uint32_t row;
    uint32_t destination_row;
    uint32_t index;

    for (index = 0; index < CONFIG_BOOT_LCD_WIDTH * CONFIG_BOOT_LCD_HEIGHT; index++)
        framebuffer[index] = (uint16_t)CONFIG_BOOT_LOGO_BACKGROUND_COLOR;
    hal_cpu_dcache_clean(framebuffer,
                         CONFIG_BOOT_LCD_WIDTH * CONFIG_BOOT_LCD_HEIGHT * 2U);

    if (nor_flash_read(flash_offset, header, sizeof(header)) != 0)
        return -1;
    file_size = read_le32(header + 2);
    pixel_offset = read_le32(header + 10);
    width = read_le32(header + 18);
    height = (int32_t)read_le32(header + 22);
    if (read_le16(header) != 0x4D42U || read_le32(header + 14) != 40U ||
        width == 0U || width > CONFIG_BOOT_LCD_WIDTH || height == 0 ||
        height == (int32_t)0x80000000U || (uint32_t)(height < 0 ? -height : height) > CONFIG_BOOT_LCD_HEIGHT ||
        read_le16(header + 26) != 1U || read_le16(header + 28) != 16U ||
        read_le32(header + 30) != BMP_COMPRESSION_BITFIELDS ||
        read_le32(header + 54) != 0xF800U || read_le32(header + 58) != 0x07E0U ||
        read_le32(header + 62) != 0x001FU || pixel_offset < BMP_HEADER_SIZE ||
        file_size < pixel_offset || file_size > partition_size)
    {
        kprintf("Boot logo header is empty or invalid; continuing without display\r\n");
        return -1;
    }

    rows = (uint32_t)(height < 0 ? -height : height);
    stride = ((width * 16U + 31U) / 32U) * 4U;
    if (stride > CONFIG_BOOT_LCD_WIDTH * 2U || rows > (file_size - pixel_offset) / stride)
    {
        kprintf("Boot logo pixel data exceeds configured region\r\n");
        return -1;
    }

    x_offset = boot_logo_x_offset(width);
    y_offset = boot_logo_y_offset(rows);
    for (row = 0; row < rows; row++)
    {
        destination_row = height > 0 ? rows - row - 1U : row;
        if (nor_flash_read(flash_offset + pixel_offset + row * stride,
                           framebuffer + (y_offset + destination_row) * CONFIG_BOOT_LCD_WIDTH + x_offset,
                           width * 2U) != 0)
            return -1;
    }

    hal_cpu_dcache_clean(framebuffer, CONFIG_BOOT_LCD_WIDTH * CONFIG_BOOT_LCD_HEIGHT * 2U);
    display_config_clocks();
    display_config_gpios();
    display_config_debe();
    display_config_tcon();
    hal_panel_init();
    display_enable_backlight();
    kprintf("Boot logo: %ux%u at (%u,%u) on %ux%u\r\n",
            width, rows, x_offset, y_offset,
            CONFIG_BOOT_LCD_WIDTH, CONFIG_BOOT_LCD_HEIGHT);
    return 0;
}

#else

int hal_display_show_boot_logo(uint32_t flash_offset, uint32_t partition_size)
{
    (void)flash_offset;
    (void)partition_size;
    return -1;
}

#endif /* CONFIG_BOOT_USING_LOGO */
