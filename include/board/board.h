/*
 * Copyright (c) 2006-2024 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 */

#ifndef _BOARD_H_
#define _BOARD_H_

#define CACHE_LINE_SIZE     32

void board_init (void);
void mmu_clean_dcache(uint32_t buffer, uint32_t size);

#endif /* _BOARD_H_ */
