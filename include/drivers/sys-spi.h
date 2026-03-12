/*
 * Copyright (c) 2006-2024 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-12-11     Evlers       first implementation
 */

#ifndef _SYS_SPI_H_
#define _SYS_SPI_H_

void sys_spi_init(void);
void sys_spi_deinit(void);
void sys_spi_select(void);
void sys_spi_deselect(void);
int sys_spi_write_then_read(void * txbuf, int txlen, void * rxbuf, int rxlen);

#endif /* _SYS_SPI_H_ */