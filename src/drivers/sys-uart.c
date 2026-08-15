/*
 * sys-uart.c
 *
 * Copyright(c) 2007-2018 Jianjun Jiang <8192542@qq.com>
 * Official site: http://xboot.org
 * Mobile phone: +86-18665388956
 * QQ: 8192542
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 */

#include <stdint.h>
#include <io.h>
#include "sys-gpio.h"

void sys_uart_init(void)
{
    uint32_t addr;
    uint32_t val;
#if defined(CONFIG_BOOT_CONSOLE_UART0)
#if defined(UART_TX_GPIO_PORT) && defined(UART_RX_GPIO_PORT) && defined(UART_TX_GPIO_PIN) && defined(UART_RX_GPIO_PIN) && defined(UART_GPIO_FUNC)
    sys_gpio_func_sel(UART_TX_GPIO_PORT, UART_TX_GPIO_PIN, UART_GPIO_FUNC);
    sys_gpio_func_sel(UART_RX_GPIO_PORT, UART_RX_GPIO_PIN, UART_GPIO_FUNC);
#else
    /* Config GPIOE1 and GPIOE0 to txd0 and rxd0 */
    sys_gpio_func_sel(GPIO_PORT_E, GPIO_PIN_1, 0x5);
    sys_gpio_func_sel(GPIO_PORT_E, GPIO_PIN_0, 0x5);
#endif

    /* Open the clock gate for uart0 */
    addr = 0x01c20068;
    val = read32(addr);
    val |= 1 << 20;
    write32(addr, val);

    /* Deassert uart0 reset */
    addr = 0x01c202d0;
    val = read32(addr);
    val |= 1 << 20;
    write32(addr, val);

    /* Config uart0 to 115200-8-1-0 */
    addr = 0x01c25000;
    write32(addr + 0x04, 0x0);
    write32(addr + 0x08, 0xf7);
    write32(addr + 0x10, 0x0);
    val = read32(addr + 0x0c);
    val |= (1 << 7);
    write32(addr + 0x0c, val);
    write32(addr + 0x00, 0x36 & 0xff);
    write32(addr + 0x04, (0x36 >> 8) & 0xff);
    val = read32(addr + 0x0c);
    val &= ~(1 << 7);
    write32(addr + 0x0c, val);
    val = read32(addr + 0x0c);
    val &= ~0x1f;
    val |= (0x3 << 0) | (0 << 2) | (0x0 << 3);
    write32(addr + 0x0c, val);
#elif defined(CONFIG_BOOT_CONSOLE_UART1)
#if defined(UART_TX_GPIO_PORT) && defined(UART_RX_GPIO_PORT) && defined(UART_TX_GPIO_PIN) && defined(UART_RX_GPIO_PIN) && defined(UART_GPIO_FUNC)
    sys_gpio_func_sel(UART_TX_GPIO_PORT, UART_TX_GPIO_PIN, UART_GPIO_FUNC);
    sys_gpio_func_sel(UART_RX_GPIO_PORT, UART_RX_GPIO_PIN, UART_GPIO_FUNC);
#else
    /* Config GPIOA3 and GPIOA2 to txd1 and rxd1 */
    sys_gpio_func_sel(GPIO_PORT_A, GPIO_PIN_3, 0x5);
    sys_gpio_func_sel(GPIO_PORT_A, GPIO_PIN_2, 0x5);
#endif

    /* Open the clock gate for uart1 */
    addr = 0x01c20068;
    val = read32(addr);
    val |= 1 << 21;
    write32(addr, val);

    /* Deassert uart1 reset */
    addr = 0x01c202d0;
    val = read32(addr);
    val |= 1 << 21;
    write32(addr, val);

    /* Config uart1 to 115200-8-1-0 */
    addr = 0x01c25400;
    write32(addr + 0x04, 0x0);
    write32(addr + 0x08, 0xf7);
    write32(addr + 0x10, 0x0);
    val = read32(addr + 0x0c);
    val |= (1 << 7);
    write32(addr + 0x0c, val);
    write32(addr + 0x00, 0x36 & 0xff);
    write32(addr + 0x04, (0x36 >> 8) & 0xff);
    val = read32(addr + 0x0c);
    val &= ~(1 << 7);
    write32(addr + 0x0c, val);
    val = read32(addr + 0x0c);
    val &= ~0x1f;
    val |= (0x3 << 0) | (0 << 2) | (0x0 << 3);
    write32(addr + 0x0c, val);
#elif defined(CONFIG_BOOT_CONSOLE_UART2)
#if defined(UART_TX_GPIO_PORT) && defined(UART_RX_GPIO_PORT) && defined(UART_TX_GPIO_PIN) && defined(UART_RX_GPIO_PIN) && defined(UART_GPIO_FUNC)
    sys_gpio_func_sel(UART_TX_GPIO_PORT, UART_TX_GPIO_PIN, UART_GPIO_FUNC);
    sys_gpio_func_sel(UART_RX_GPIO_PORT, UART_RX_GPIO_PIN, UART_GPIO_FUNC);
#else
    /* Config GPIOE8 and GPIOE7 to txd2 and rxd2 */
    sys_gpio_func_sel(GPIO_PORT_E, GPIO_PIN_8, 0x3);
    sys_gpio_func_sel(GPIO_PORT_E, GPIO_PIN_7, 0x3);
#endif

    /* Open the clock gate for uart2 */
    addr = 0x01c20068;
    val = read32(addr);
    val |= 1 << 22;
    write32(addr, val);

    /* Deassert uart2 reset */
    addr = 0x01c202d0;
    val = read32(addr);
    val |= 1 << 22;
    write32(addr, val);

    /* Config uart2 to 115200-8-1-0 */
    addr = 0x01c25800;
    write32(addr + 0x04, 0x0);
    write32(addr + 0x08, 0xf7);
    write32(addr + 0x10, 0x0);
    val = read32(addr + 0x0c);
    val |= (1 << 7);
    write32(addr + 0x0c, val);
    write32(addr + 0x00, 0x36 & 0xff);
    write32(addr + 0x04, (0x36 >> 8) & 0xff);
    val = read32(addr + 0x0c);
    val &= ~(1 << 7);
    write32(addr + 0x0c, val);
    val = read32(addr + 0x0c);
    val &= ~0x1f;
    val |= (0x3 << 0) | (0 << 2) | (0x0 << 3);
    write32(addr + 0x0c, val);
#endif
}

static void sys_uart_putc(char c)
{
#if defined(CONFIG_BOOT_CONSOLE_UART0)
    uint32_t addr = 0x01c25000;
#elif defined(CONFIG_BOOT_CONSOLE_UART1)
    uint32_t addr = 0x01c25400;
#elif defined(CONFIG_BOOT_CONSOLE_UART2)
    uint32_t addr = 0x01c25800;
#endif

    while((read32(addr + 0x7c) & (0x1 << 1)) == 0);
    write32(addr + 0x00, c);
}

void sys_uart_puts(char *s)
{
    while(*s)
    {
        sys_uart_putc(*s);
        s++;
    }
}

void sys_uart_wait_tx_done(void)
{
#if defined(CONFIG_BOOT_CONSOLE_UART0)
    uint32_t addr = 0x01c25000;
#elif defined(CONFIG_BOOT_CONSOLE_UART1)
    uint32_t addr = 0x01c25400;
#elif defined(CONFIG_BOOT_CONSOLE_UART2)
    uint32_t addr = 0x01c25800;
#endif

    while((read32(addr + 0x7c) & (0x1 << 2)) == 0);
    while((read32(addr + 0x7c) & (0x1 << 0)));
}
