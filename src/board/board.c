/*
 * Copyright (c) 2006-2024 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 */

#include <stdint.h>
#include "board.h"
#include "hal_platform.h"

void board_init (void)
{
    (void)hal_platform_init();
}
