/*
 * Copyright (c) 2006-2024 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 */

#ifndef _UTILS_H_
#define _UTILS_H_

/* return_to_fel() - Return to BROM from SPL
 *
 * This returns back into the BROM after U-Boot SPL has performed its initial
 * init. It uses the provided lr and sp to do so.
 *
 * @lr:     BROM link register value (return address)
 * @sp:     BROM stack pointer
 */
void return_to_fel(uint32_t lr, uint32_t sp);

#endif /* _UTILS_H_ */
