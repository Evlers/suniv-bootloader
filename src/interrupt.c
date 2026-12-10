/*
 * Copyright (c) 2024-2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 */

#include "kservice.h"

void interrupt_handle_exception(void * regs)
{
    kprintf("Unknown interrupt\r\n");
}
