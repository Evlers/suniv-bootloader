/*
 * hal-clock.c
 *
 * Copyright(c) 2007-2023 Jianjun Jiang <8192542@qq.com>
 * Modifications Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 *
 * Derived from the xboot SUNIV clock driver and refactored behind a
 * validated, runtime-configurable HAL interface.
 * See LICENSES/xboot-MIT.txt for the complete license notice.
 */

#include "hal_clock.h"
#include "hal_mmio.h"
#include <reg-ccu.h>

#define CCU_REGISTER(_offset) (F1C100S_CCU_BASE + (_offset))
#define PLL_ENABLE            (1U << 31)
#define PLL_LOCKED            (1U << 28)

static void clock_delay(uint32_t loops)
{
    __asm__ __volatile__("1:\n" "subs %0, %1, #1\n"
                         "bne 1b" : "=r" (loops) : "0" (loops));
}

static int wait_pll_stable(uintptr_t address, uint32_t timeout)
{
    while ((hal_mmio_read32(address) & PLL_LOCKED) == 0U)
    {
        if (timeout-- == 0U)
            return HAL_TIMEOUT;
    }
    return HAL_OK;
}

static int clock_set_cpu_pll(uint32_t oscillator_hz, uint32_t target_hz,
                             uint32_t timeout)
{
    uint32_t divider;
    uint32_t n;
    uint32_t value;

    if (target_hz < oscillator_hz || target_hz > 720000000U ||
        target_hz % oscillator_hz != 0U)
        return HAL_INVALID;

    divider = target_hz / oscillator_hz;
    if (divider == 0U || divider > 32U)
        return HAL_INVALID;
    n = divider - 1U;

    value = hal_mmio_read32(CCU_REGISTER(CCU_PLL_CPU_CTRL));
    value &= ~((0x3U << 16) | (0x1FU << 8) | (0x3U << 4) | 0x3U);
    value |= PLL_ENABLE | (n << 8);
    hal_mmio_write32(CCU_REGISTER(CCU_PLL_CPU_CTRL), value);
    return wait_pll_stable(CCU_REGISTER(CCU_PLL_CPU_CTRL), timeout);
}

static uint32_t clock_read_video_pll(uint32_t oscillator_hz)
{
    uint32_t value = hal_mmio_read32(CCU_REGISTER(CCU_PLL_VIDEO_CTRL));
    uint32_t n;
    uint32_t m;

    if ((value & PLL_ENABLE) == 0U)
        return 0U;
    if ((value & (1U << 24)) == 0U)
        return (value & (1U << 25)) ? 270000000U : 297000000U;

    n = ((value >> 8) & 0x7FU) + 1U;
    m = (value & 0xFU) + 1U;
    return oscillator_hz * n / m;
}

static int clock_set_video_pll(uint32_t oscillator_hz, uint32_t target_hz,
                               uint32_t timeout)
{
    uint32_t m;
    uint32_t n;

    if (clock_read_video_pll(oscillator_hz) == target_hz)
        return HAL_OK;

    for (m = 1U; m <= 16U; m++)
    {
        uint64_t product = (uint64_t)target_hz * m;

        if (product % oscillator_hz != 0U)
            continue;
        n = (uint32_t)(product / oscillator_hz);
        if (n == 0U || n > 128U)
            continue;
        hal_mmio_write32(CCU_REGISTER(CCU_PLL_VIDEO_CTRL),
                         PLL_ENABLE | (1U << 24) |
                         ((n - 1U) << 8) | (m - 1U));
        return wait_pll_stable(CCU_REGISTER(CCU_PLL_VIDEO_CTRL), timeout);
    }
    return HAL_INVALID;
}

int hal_clock_init(const struct hal_clock_config *config)
{
    uint32_t value;
    int status;

    if (config == NULL || config->oscillator_hz == 0U ||
        config->timeout_cycles == 0U)
        return HAL_INVALID;

    hal_mmio_write32(CCU_REGISTER(CCU_PLL_STABLE_TIME0), 0x1FFU);
    hal_mmio_write32(CCU_REGISTER(CCU_PLL_STABLE_TIME1), 0x1FFU);

    hal_mmio_update_bits(CCU_REGISTER(CCU_CPU_CFG), 0x3U << 16, 1U << 16);
    clock_delay(100U);

    status = clock_set_video_pll(config->oscillator_hz,
                                 config->video_pll_hz,
                                 config->timeout_cycles);
    if (status != HAL_OK)
        return status;
    hal_mmio_write32(CCU_REGISTER(CCU_PLL_PERIPH_CTRL), 0x80041800U);
    clock_delay(100U);
    hal_mmio_write32(CCU_REGISTER(CCU_AHB_APB_CFG), 0x00003180U);
    clock_delay(100U);

    value = (1U << 26) | (1U << 24) | 0xFU;
    hal_mmio_set_bits(CCU_REGISTER(CCU_DRAM_CLK_GATE), value);
    clock_delay(100U);

    status = clock_set_cpu_pll(config->oscillator_hz, config->cpu_hz,
                               config->timeout_cycles);
    if (status != HAL_OK)
        return status;
    hal_mmio_update_bits(CCU_REGISTER(CCU_CPU_CFG), 0x3U << 16, 2U << 16);
    clock_delay(100U);
    return HAL_OK;
}

uint32_t hal_clock_video_pll_hz(uint32_t oscillator_hz)
{
    if (oscillator_hz == 0U)
        return 0U;
    return clock_read_video_pll(oscillator_hz);
}
