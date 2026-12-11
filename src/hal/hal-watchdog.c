/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#include "hal_mmio.h"
#include "hal_watchdog.h"

#define SUNIV_WDOG_BASE           0x01C20CA0U
#define SUNIV_WDOG_CTRL           (SUNIV_WDOG_BASE + 0x10U)
#define SUNIV_WDOG_CFG            (SUNIV_WDOG_BASE + 0x14U)
#define SUNIV_WDOG_MODE           (SUNIV_WDOG_BASE + 0x18U)
#define SUNIV_WDOG_MODE_ENABLE    (1U << 0)
#define SUNIV_WDOG_CODE_SHIFT     4U
#define SUNIV_WDOG_CFG_RESET_SOC  (1U << 0)
#define SUNIV_WDOG_RESTART_KEY    ((0x0A57U << 1) | 1U)

struct suniv_watchdog_interval
{
    uint32_t timeout_ms;
    uint32_t code;
};

/*
 * The interval selector lives in WDOG_MODE bits 7:4 (same encoding as the
 * Linux sunxi-wdt driver). Code 0 selects the 0.5 s panic interval used by
 * hal_watchdog_restart(); codes 1..0xB select 1..16 s.
 */
static const struct suniv_watchdog_interval suniv_watchdog_intervals[] =
{
    { 1000U,  0x1U },
    { 2000U,  0x2U },
    { 3000U,  0x3U },
    { 4000U,  0x4U },
    { 5000U,  0x5U },
    { 6000U,  0x6U },
    { 8000U,  0x7U },
    { 10000U, 0x8U },
    { 12000U, 0x9U },
    { 14000U, 0xAU },
    { 16000U, 0xBU },
};

void hal_watchdog_start(uint32_t timeout_ms)
{
    uint32_t code = 0xBU;

    for (uint32_t i = 0U; i < sizeof(suniv_watchdog_intervals) /
                                  sizeof(suniv_watchdog_intervals[0]); i++)
    {
        if (timeout_ms <= suniv_watchdog_intervals[i].timeout_ms)
        {
            code = suniv_watchdog_intervals[i].code;
            break;
        }
    }

    hal_mmio_write32(SUNIV_WDOG_CFG, SUNIV_WDOG_CFG_RESET_SOC);
    hal_mmio_write32(SUNIV_WDOG_MODE, 0U);
    hal_mmio_write32(SUNIV_WDOG_MODE,
                     (code << SUNIV_WDOG_CODE_SHIFT) | SUNIV_WDOG_MODE_ENABLE);
    hal_mmio_write32(SUNIV_WDOG_CTRL, SUNIV_WDOG_RESTART_KEY);
}

void hal_watchdog_restart(void)
{
    hal_mmio_write32(SUNIV_WDOG_CFG, SUNIV_WDOG_CFG_RESET_SOC);
    hal_mmio_write32(SUNIV_WDOG_MODE, 0U);
    hal_mmio_write32(SUNIV_WDOG_MODE, SUNIV_WDOG_MODE_ENABLE);
    hal_mmio_write32(SUNIV_WDOG_CTRL, SUNIV_WDOG_RESTART_KEY);

    for (;;)
    {
    }
}

void hal_watchdog_disable(void)
{
    hal_mmio_write32(SUNIV_WDOG_MODE, 0U);
}
