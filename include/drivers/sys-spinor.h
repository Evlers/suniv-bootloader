/*
 * Copyright (c) 2006-2024 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-12-11     Evlers       first implementation
 */

#ifndef _SYS_SPINOR_H_
#define _SYS_SPINOR_H_

void sys_spinor_init(void);
void sys_spinor_exit(void);
void sys_spinor_read(int addr, void * buf, int count);

#endif /* _SYS_SPINOR_H_ */