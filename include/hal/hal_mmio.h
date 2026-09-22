/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 *
 * This is the only bootloader header that performs memory-mapped I/O.
 * Peripheral HAL implementations use these accessors; upper layers must not.
 */

#ifndef BOOT_HAL_MMIO_H
#define BOOT_HAL_MMIO_H

#include <stdint.h>
#include <barrier.h>

static inline uint8_t hal_mmio_read8(uintptr_t address)
{
    return *(volatile uint8_t *)address;
}

static inline uint32_t hal_mmio_read32(uintptr_t address)
{
    return *(volatile uint32_t *)address;
}

static inline void hal_mmio_write8(uintptr_t address, uint8_t value)
{
    *(volatile uint8_t *)address = value;
}

static inline void hal_mmio_write32(uintptr_t address, uint32_t value)
{
    *(volatile uint32_t *)address = value;
}

static inline void hal_mmio_set_bits(uintptr_t address, uint32_t mask)
{
    hal_mmio_write32(address, hal_mmio_read32(address) | mask);
}

static inline void hal_mmio_clear_bits(uintptr_t address, uint32_t mask)
{
    hal_mmio_write32(address, hal_mmio_read32(address) & ~mask);
}

static inline void hal_mmio_update_bits(uintptr_t address, uint32_t mask,
                                        uint32_t value)
{
    uint32_t current = hal_mmio_read32(address);

    hal_mmio_write32(address, (current & ~mask) | (value & mask));
}

#endif /* BOOT_HAL_MMIO_H */
