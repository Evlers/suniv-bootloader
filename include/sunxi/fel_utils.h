/*
 * Copyright (c) 2006-2024 Evlers
 *
 * SPDX-License-Identifier: MIT
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 * 2026-08-11     Evlers       document early BROM entry usage
 */

#ifndef _UTILS_H_
#define _UTILS_H_

/* return_to_fel() - Return to BROM from SPL
 *
 * Restore the BROM CPU state saved at Bootloader entry, then branch to the
 * requested BROM continuation or entry point. Call this before changing any
 * clock or peripheral state when entering FEL from a normal SPI boot.
 *
 * @sp:     BROM stack pointer
 * @lr:     BROM link register value (return address)
 */
void return_to_fel(uint32_t sp, uint32_t lr);

#endif /* _UTILS_H_ */
