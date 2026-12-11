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

#define HAL_TIMEOUT_CYCLES         0x00FFFFFFU
#define SUPPORTED_DRAM_SIZE_32_MB  32U
#define SUPPORTED_DRAM_SIZE_64_MB  64U
#define FEL_REQUEST_MAGIC          SUNIV_BOOT_MAILBOX_FEL_MAGIC

static struct hal_uart console_uart;
static struct hal_spi boot_spi;

static const struct hal_platform_config platform_config = {
    .clock = {
        .cpu_hz = BOOT_BOARD_CPU_HZ,
        .video_pll_hz = BOOT_BOARD_VIDEO_PLL_HZ,
        .oscillator_hz = BOOT_BOARD_OSCILLATOR_HZ,
        .timeout_cycles = HAL_TIMEOUT_CYCLES,
    },
    .dram = {
        .base = BOOT_BOARD_DRAM_BASE,
        .clock_hz = BOOT_BOARD_DRAM_CLOCK_HZ,
        .access_mode = BOOT_BOARD_DRAM_ACCESS_MODE,
        .chip_selects = BOOT_BOARD_DRAM_CHIP_SELECTS,
        .ddr8_remap = BOOT_BOARD_DRAM_DDR8_REMAP,
        .type = BOOT_BOARD_DRAM_TYPE,
        .bus_width = BOOT_BOARD_DRAM_BUS_WIDTH,
        .column_width = BOOT_BOARD_DRAM_COLUMN_WIDTH,
        .row_width = BOOT_BOARD_DRAM_ROW_WIDTH,
        .banks = BOOT_BOARD_DRAM_BANKS,
        .cas = BOOT_BOARD_DRAM_CAS,
        .timeout_cycles = HAL_TIMEOUT_CYCLES,
    },
    .console = {
        .instance = BOOT_BOARD_CONSOLE_INSTANCE,
        .input_clock_hz = BOOT_BOARD_CONSOLE_INPUT_CLOCK_HZ,
        .baud_rate = BOOT_BOARD_CONSOLE_BAUD_RATE,
        .timeout_cycles = HAL_TIMEOUT_CYCLES,
        .tx_pin = HAL_GPIO_PIN(
            BOOT_BOARD_CONSOLE_TX_PORT, BOOT_BOARD_CONSOLE_TX_PIN,
            BOOT_BOARD_CONSOLE_TX_FUNCTION, BOOT_BOARD_CONSOLE_TX_PULL,
            BOOT_BOARD_CONSOLE_TX_DRIVE),
        .rx_pin = HAL_GPIO_PIN(
            BOOT_BOARD_CONSOLE_RX_PORT, BOOT_BOARD_CONSOLE_RX_PIN,
            BOOT_BOARD_CONSOLE_RX_FUNCTION, BOOT_BOARD_CONSOLE_RX_PULL,
            BOOT_BOARD_CONSOLE_RX_DRIVE),
    },
    .boot_flash_spi = {
        .instance = BOOT_BOARD_FLASH_SPI_INSTANCE,
        .chip_select = BOOT_BOARD_FLASH_SPI_CHIP_SELECT,
        .mode = BOOT_BOARD_FLASH_SPI_MODE,
        .input_clock_hz = BOOT_BOARD_FLASH_SPI_INPUT_CLOCK_HZ,
        .frequency_hz = BOOT_BOARD_FLASH_SPI_FREQUENCY_HZ,
        .timeout_cycles = HAL_TIMEOUT_CYCLES,
        .clock_pin = HAL_GPIO_PIN(
            BOOT_BOARD_FLASH_SPI_CLOCK_PORT, BOOT_BOARD_FLASH_SPI_CLOCK_PIN,
            BOOT_BOARD_FLASH_SPI_CLOCK_FUNCTION,
            BOOT_BOARD_FLASH_SPI_CLOCK_PULL,
            BOOT_BOARD_FLASH_SPI_CLOCK_DRIVE),
        .chip_select_pin = HAL_GPIO_PIN(
            BOOT_BOARD_FLASH_SPI_CS_PORT, BOOT_BOARD_FLASH_SPI_CS_PIN,
            BOOT_BOARD_FLASH_SPI_CS_FUNCTION,
            BOOT_BOARD_FLASH_SPI_CS_PULL, BOOT_BOARD_FLASH_SPI_CS_DRIVE),
        .mosi_pin = HAL_GPIO_PIN(
            BOOT_BOARD_FLASH_SPI_MOSI_PORT, BOOT_BOARD_FLASH_SPI_MOSI_PIN,
            BOOT_BOARD_FLASH_SPI_MOSI_FUNCTION,
            BOOT_BOARD_FLASH_SPI_MOSI_PULL,
            BOOT_BOARD_FLASH_SPI_MOSI_DRIVE),
        .miso_pin = HAL_GPIO_PIN(
            BOOT_BOARD_FLASH_SPI_MISO_PORT, BOOT_BOARD_FLASH_SPI_MISO_PIN,
            BOOT_BOARD_FLASH_SPI_MISO_FUNCTION,
            BOOT_BOARD_FLASH_SPI_MISO_PULL,
            BOOT_BOARD_FLASH_SPI_MISO_DRIVE),
    },
};

void hal_jtag_init(void);

const struct hal_platform_config *hal_platform_config_get(void)
{
    return &platform_config;
}

uint32_t hal_platform_dram_size_mb(void)
{
    return boot_mailbox.dram_size_mb;
}

static void hal_platform_request_fel(void)
{
    boot_mailbox.fel_request = FEL_REQUEST_MAGIC;
    hal_watchdog_restart();
}

void hal_platform_early_init(void)
{
    uint32_t detected_size_mb;

    /* Keep early values local: the linked platform_config is used only after
     * relocation, while DRAM-backed .data is not available at this stage.
     */
    struct hal_clock_config clock = {
        BOOT_BOARD_CPU_HZ,
        BOOT_BOARD_VIDEO_PLL_HZ,
        BOOT_BOARD_OSCILLATOR_HZ,
        HAL_TIMEOUT_CYCLES,
    };
    struct hal_dram_config dram = {
        BOOT_BOARD_DRAM_BASE, BOOT_BOARD_DRAM_CLOCK_HZ,
        BOOT_BOARD_DRAM_ACCESS_MODE,
        BOOT_BOARD_DRAM_CHIP_SELECTS, BOOT_BOARD_DRAM_DDR8_REMAP,
        BOOT_BOARD_DRAM_TYPE, BOOT_BOARD_DRAM_BUS_WIDTH,
        BOOT_BOARD_DRAM_COLUMN_WIDTH, BOOT_BOARD_DRAM_ROW_WIDTH,
        BOOT_BOARD_DRAM_BANKS, BOOT_BOARD_DRAM_CAS,
        HAL_TIMEOUT_CYCLES,
    };

    hal_jtag_init();
    if (hal_clock_init(&clock) != HAL_OK)
        hal_platform_request_fel();
    /* hal_dram_init performs a destructive geometry probe before relocation.
     * Reject 16 MiB and unknown geometries because the shared linker layout is
     * deliberately defined for the common 32 MiB minimum.
     */
    if (hal_dram_init(&dram, &detected_size_mb) != HAL_OK ||
        (detected_size_mb != SUPPORTED_DRAM_SIZE_32_MB &&
         detected_size_mb != SUPPORTED_DRAM_SIZE_64_MB))
    {
        hal_platform_request_fel();
        return;
    }

    /* Publish only a validated capacity. The Application accepts the same
     * two values and safely falls back to 32 MiB for direct FEL startup.
     */
    boot_mailbox.dram_size_mb = detected_size_mb;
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
