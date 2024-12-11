/*
 * Copyright (c) 2006-2024 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 */

#include <stdint.h>
#include "board.h"

extern void sys_uart_init(void);

void board_init (void)
{
    sys_uart_init();
}
