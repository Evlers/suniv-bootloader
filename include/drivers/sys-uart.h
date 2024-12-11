/*
 * Copyright (c) 2006-2024 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-12-11     Evlers       first implementation
 */

#ifndef _SYS_UART_H_
#define _SYS_UART_H_

void sys_uart_init(void);
void sys_uart_puts(char *s);
void sys_uart_wait_tx_done(void);

#endif /* _SYS_UART_H_ */
