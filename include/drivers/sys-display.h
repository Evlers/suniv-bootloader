/*
 * Copyright (c) 2026 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-08-08     Evlers       first implementation
 */

#ifndef _SYS_DISPLAY_H_
#define _SYS_DISPLAY_H_

#include <stdint.h>

int sys_display_show_boot_logo(uint32_t flash_offset, uint32_t partition_size);

#endif /* _SYS_DISPLAY_H_ */
