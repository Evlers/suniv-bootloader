/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#include <stddef.h>
#include "hal_platform.h"
#include "hal_interrupt.h"
#include "hal_watchdog.h"
#include "boot_mailbox.h"

#define OSCILLATOR_HZ       24000000U
#define DRAM_BASE           0x80000000U

#if defined(CONFIG_BOOT_SOC_F1C200S)
#define EXPECTED_DRAM_MB    64U
#else
#define EXPECTED_DRAM_MB    32U
#endif

#if defined(CONFIG_BOOT_CONSOLE_UART0)
#define CONSOLE_INSTANCE    0U
#define CONSOLE_TX_PORT     HAL_GPIO_PORT_E
#define CONSOLE_TX_PIN      1U
#define CONSOLE_RX_PORT     HAL_GPIO_PORT_E
#define CONSOLE_RX_PIN      0U
#define CONSOLE_FUNCTION    HAL_GPIO_FUNCTION_5
#elif defined(CONFIG_BOOT_CONSOLE_UART2)
#define CONSOLE_INSTANCE    2U
#define CONSOLE_TX_PORT     HAL_GPIO_PORT_E
#define CONSOLE_TX_PIN      8U
#define CONSOLE_RX_PORT     HAL_GPIO_PORT_E
#define CONSOLE_RX_PIN      7U
#define CONSOLE_FUNCTION    HAL_GPIO_FUNCTION_3
#else
#define CONSOLE_INSTANCE    1U
#define CONSOLE_TX_PORT     HAL_GPIO_PORT_A
#define CONSOLE_TX_PIN      3U
#define CONSOLE_RX_PORT     HAL_GPIO_PORT_A
#define CONSOLE_RX_PIN      2U
#define CONSOLE_FUNCTION    HAL_GPIO_FUNCTION_5
#endif

static struct hal_uart console_uart;
static struct hal_spi boot_spi;

static const struct hal_platform_config platform_config = {
    .clock = {
        .cpu_hz = CONFIG_BOOT_CPU_FREQ,
        .video_pll_hz = CONFIG_BOOT_VIDEO_PLL_FREQ,
        .oscillator_hz = OSCILLATOR_HZ,
        .timeout_cycles = CONFIG_BOOT_HAL_TIMEOUT_CYCLES,
    },
    .dram = {
        .base = DRAM_BASE,
        .expected_size_mb = EXPECTED_DRAM_MB,
        .clock_hz = CONFIG_BOOT_DRAM_FREQ,
        .access_mode = 1U,
        .chip_selects = 1U,
        .ddr8_remap = 0U,
        .type = HAL_DRAM_DDR,
        .bus_width = 16U,
        .column_width = 10U,
        .row_width = 13U,
        .banks = 4U,
        .cas = 3U,
        .timeout_cycles = CONFIG_BOOT_HAL_TIMEOUT_CYCLES,
        .size_cache = &boot_mailbox.dram_size_cache,
    },
    .console = {
        .instance = CONSOLE_INSTANCE,
        .input_clock_hz = CONFIG_BOOT_APB_UART_CLOCK,
        .baud_rate = CONFIG_BOOT_CONSOLE_BAUD_RATE,
        .timeout_cycles = CONFIG_BOOT_HAL_TIMEOUT_CYCLES,
        .tx_pin = HAL_GPIO_PIN(CONSOLE_TX_PORT, CONSOLE_TX_PIN,
                               CONSOLE_FUNCTION, HAL_GPIO_PULL_NONE, 1U),
        .rx_pin = HAL_GPIO_PIN(CONSOLE_RX_PORT, CONSOLE_RX_PIN,
                               CONSOLE_FUNCTION, HAL_GPIO_PULL_UP, 1U),
    },
    .boot_flash_spi = {
        .instance = 0U,
        .chip_select = 0U,
        .mode = 0U,
        .input_clock_hz = CONFIG_BOOT_SPI_INPUT_CLOCK,
        .frequency_hz = CONFIG_BOOT_SPI_FREQUENCY,
        .timeout_cycles = CONFIG_BOOT_HAL_TIMEOUT_CYCLES,
        .clock_pin = HAL_GPIO_PIN(HAL_GPIO_PORT_C, 0U, HAL_GPIO_FUNCTION_2,
                                  HAL_GPIO_PULL_NONE, 2U),
        .chip_select_pin = HAL_GPIO_PIN(HAL_GPIO_PORT_C, 1U,
                                        HAL_GPIO_FUNCTION_2,
                                        HAL_GPIO_PULL_UP, 2U),
        .mosi_pin = HAL_GPIO_PIN(HAL_GPIO_PORT_C, 2U, HAL_GPIO_FUNCTION_2,
                                 HAL_GPIO_PULL_NONE, 2U),
        .miso_pin = HAL_GPIO_PIN(HAL_GPIO_PORT_C, 3U, HAL_GPIO_FUNCTION_2,
                                 HAL_GPIO_PULL_UP, 2U),
    },
};

void hal_jtag_init(void);

const struct hal_platform_config *hal_platform_config_get(void)
{
    return &platform_config;
}

void hal_platform_early_init(void)
{
    /* Keep early values local: DRAM-backed .data is not available yet. */
    struct hal_clock_config clock = {
        CONFIG_BOOT_CPU_FREQ,
        CONFIG_BOOT_VIDEO_PLL_FREQ,
        OSCILLATOR_HZ,
        CONFIG_BOOT_HAL_TIMEOUT_CYCLES,
    };
    struct hal_dram_config dram = {
        DRAM_BASE, EXPECTED_DRAM_MB, CONFIG_BOOT_DRAM_FREQ,
        1U, 1U, 0U, HAL_DRAM_DDR, 16U, 10U, 13U, 4U, 3U,
        CONFIG_BOOT_HAL_TIMEOUT_CYCLES, &boot_mailbox.dram_size_cache,
    };

    hal_jtag_init();
    if (hal_clock_init(&clock) != HAL_OK)
        for (;;)
        {
        }
    if (hal_dram_init(&dram, NULL) != HAL_OK)
        for (;;)
        {
        }
}

void hal_platform_runtime_prepare(void)
{
    hal_watchdog_disable();
    hal_interrupt_mask_all();
}

int hal_platform_init(void)
{
    return hal_uart_init(&console_uart, &platform_config.console);
}

struct hal_uart *hal_platform_console(void)
{
    return &console_uart;
}

struct hal_spi *hal_platform_boot_spi(void)
{
    return &boot_spi;
}
