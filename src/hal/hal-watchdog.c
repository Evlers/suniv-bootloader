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
#define SUNIV_WDOG_RESTART_KEY    ((0x0A57U << 1) | 1U)

void hal_watchdog_restart(void)
{
    hal_mmio_write32(SUNIV_WDOG_CFG, 1U);
    hal_mmio_write32(SUNIV_WDOG_MODE, 0U);
    hal_mmio_write32(SUNIV_WDOG_MODE, 1U);
    hal_mmio_write32(SUNIV_WDOG_CTRL, SUNIV_WDOG_RESTART_KEY);

    for (;;)
    {
    }
}

void hal_watchdog_disable(void)
{
    hal_mmio_write32(SUNIV_WDOG_MODE, 0U);
}
