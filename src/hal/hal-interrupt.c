/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#include "hal_interrupt.h"
#include "hal_mmio.h"

#define SUNIV_INTC_MASK0 0x01C20430U
#define SUNIV_INTC_MASK1 0x01C20434U

void hal_interrupt_mask_all(void)
{
    hal_mmio_write32(SUNIV_INTC_MASK0, 0xFFFFFFFFU);
    hal_mmio_write32(SUNIV_INTC_MASK1, 0xFFFFFFFFU);
}
