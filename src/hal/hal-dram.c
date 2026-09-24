/*
 * hal-dram.c
 *
 * Copyright(c) 2007-2023 Jianjun Jiang <8192542@qq.com>
 * Modifications Copyright (c) 2026 Evlers
 * Official site: http://xboot.org
 * Mobile phone: +86-18665388956
 * QQ: 8192542
 *
 * SPDX-License-Identifier: MIT
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 */

#include <stdint.h>
#include <reg-ccu.h>
#include <reg-dram.h>
#include "hal_dram.h"
#include "hal_mmio.h"

#define SDR_T_CAS           (0x2)
#define SDR_T_RAS           (0x8)
#define SDR_T_RCD           (0x3)
#define SDR_T_RP            (0x3)
#define SDR_T_WR            (0x3)
#define SDR_T_RFC           (0xd)
#define SDR_T_XSR           (0xf9)
#define SDR_T_RC            (0xb)
#define SDR_T_INIT          (0x8)
#define SDR_T_INIT_REF      (0x7)
#define SDR_T_WTR           (0x2)
#define SDR_T_RRD           (0x2)
#define SDR_T_XP            (0x0)

struct dram_para_t
{
    uint32_t base;              /* dram base address */
    uint32_t size;              /* dram size (unit: MByte) */
    uint32_t clk;               /* dram work clock (unit: MHz) */
    uint32_t access_mode;       /* 0: interleave mode 1: sequence mode */
    uint32_t cs_num;            /* dram chip count  1: one chip  2: two chip */
    uint32_t ddr8_remap;        /* for 8bits data width DDR 0: normal  1: 8bits */
    enum hal_dram_type sdr_ddr;
    uint32_t bwidth;            /* dram bus width */
    uint32_t col_width;         /* column address width */
    uint32_t row_width;         /* row address width */
    uint32_t bank_size;         /* dram bank count */
    uint32_t cas;               /* dram cas */
    uint32_t timeout_cycles;
};

static inline void sdelay(int loops)
{
    __asm__ __volatile__ ("1:\n" "subs %0, %1, #1\n"
        "bne 1b":"=r" (loops):"0"(loops));
}

static void dram_delay(int ms)
{
    sdelay(ms * 2 * 1000);
}

static int dram_initial(uint32_t timeout_cycles)
{
    uint32_t time = timeout_cycles;

    hal_mmio_write32(F1C100S_DRAM_BASE + DRAM_SCTLR, hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_SCTLR) | 0x1);
    while((hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_SCTLR) & 0x1) && time--)
    {
        if(time == 0)
            return 0;
    }
    return 1;
}

static int dram_delay_scan(uint32_t timeout_cycles)
{
    uint32_t time = timeout_cycles;

    hal_mmio_write32(F1C100S_DRAM_BASE + DRAM_DDLYR, hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_DDLYR) | 0x1);
    while((hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_DDLYR) & 0x1) && time--)
    {
        if(time == 0)
            return 0;
    }
    return 1;
}

static void dram_set_autofresh_cycle(uint32_t clk)
{
    uint32_t val = 0;
    uint32_t row = 0;
    uint32_t temp = 0;

    row = hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_SCONR);
    row &= 0x1e0;
    row >>= 0x5;

    if(row == 0xc)
    {
        if(clk >= 1000000)
        {
            temp = clk + (clk >> 3) + (clk >> 4) + (clk >> 5);
            while(temp >= (10000000 >> 6))
            {
                temp -= (10000000 >> 6);
                val++;
            }
        }
        else
        {
            val = (clk * 499) >> 6;
        }
    }
    else if(row == 0xb)
    {
        if(clk >= 1000000)
        {
            temp = clk + (clk >> 3) + (clk >> 4) + (clk >> 5);
            while(temp >= (10000000 >> 7))
            {
                temp -= (10000000 >> 7);
                val++;
            }
        }
        else
        {
            val = (clk * 499) >> 5;
        }
    }
    hal_mmio_write32(F1C100S_DRAM_BASE + DRAM_SREFR, val);
}

static int dram_para_setup(struct dram_para_t * para)
{
    uint32_t val = 0;

    val = (para->ddr8_remap) |
        (0x1 << 1) |
        ((para->bank_size >> 2) << 3) |
        ((para->cs_num >> 1) << 4) |
        ((para->row_width - 1) << 5) |
        ((para->col_width - 1) << 9) |
        ((para->sdr_ddr ? (para->bwidth >> 4) : (para->bwidth >> 5)) << 13) |
        (para->access_mode << 15) |
        (para->sdr_ddr << 16);

    hal_mmio_write32(F1C100S_DRAM_BASE + DRAM_SCONR, val);
    hal_mmio_write32(F1C100S_DRAM_BASE + DRAM_SCTLR, hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_SCTLR) | (0x1 << 19));
    return dram_initial(para->timeout_cycles);
}

static uint32_t dram_check_delay(uint32_t bwidth)
{
    uint32_t dsize;
    uint32_t i,j;
    uint32_t num = 0;
    uint32_t dflag = 0;

    dsize = ((bwidth == 16) ? 4 : 2);
    for(i = 0; i < dsize; i++)
    {
        if(i == 0)
            dflag = hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_DRPTR0);
        else if(i == 1)
            dflag = hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_DRPTR1);
        else if(i == 2)
            dflag = hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_DRPTR2);
        else if(i == 3)
            dflag = hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_DRPTR3);

        for(j = 0; j < 32; j++)
        {
            if(dflag & 0x1)
                num++;
            dflag >>= 1;
        }
    }
    return num;
}

static int sdr_readpipe_scan(uint32_t base)
{
    uint32_t k = 0;

    for(k = 0; k < 32; k++)
    {
        hal_mmio_write32(base + 4U * k, k);
    }
    for(k = 0; k < 32; k++)
    {
        if(hal_mmio_read32(base + 4U * k) != k)
            return 0;
    }
    return 1;
}

static uint32_t sdr_readpipe_select(uint32_t base)
{
    uint32_t value = 0;
    uint32_t i = 0;
    for(i = 0; i < 8; i++)
    {
        hal_mmio_write32(F1C100S_DRAM_BASE + DRAM_SCTLR, (hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_SCTLR) & (~(0x7 << 6))) | (i << 6));
        if(sdr_readpipe_scan(base))
        {
            value = i;
            return value;
        }
    }
    return value;
}

static uint32_t dram_check_type(struct dram_para_t * para)
{
    uint32_t val = 0;
    uint32_t times = 0;
    uint32_t i;

    for(i = 0; i < 8; i++)
    {
        val = hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_SCTLR);
        val &= ~(0x7 << 6);
        val |= (i << 6);
        hal_mmio_write32(F1C100S_DRAM_BASE + DRAM_SCTLR, val);

        dram_delay_scan(para->timeout_cycles);
        if(hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_DDLYR) & 0x30)
            times++;
    }

    if(times == 8)
    {
        para->sdr_ddr = HAL_DRAM_SDR;
        return 0;
    }
    else
    {
        para->sdr_ddr = HAL_DRAM_DDR;
        return 1;
    }
}

static uint32_t dram_scan_readpipe(struct dram_para_t * para)
{
    uint32_t i, rp_best = 0, rp_val = 0;
    uint32_t val = 0;
    uint32_t readpipe[8];

    if(para->sdr_ddr == HAL_DRAM_DDR)
    {
        for(i = 0; i < 8; i++)
        {
            val = hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_SCTLR);
            val &= ~(0x7 << 6);
            val |= (i << 6);
            hal_mmio_write32(F1C100S_DRAM_BASE + DRAM_SCTLR, val);
            dram_delay_scan(para->timeout_cycles);
            readpipe[i] = 0;
            if((((hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_DDLYR) >> 4) & 0x3) == 0x0) &&
                (((hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_DDLYR) >> 4) & 0x1) == 0x0))
            {
                readpipe[i] = dram_check_delay(para->bwidth);
            }
            if(rp_val < readpipe[i])
            {
                rp_val = readpipe[i];
                rp_best = i;
            }
        }
        val = hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_SCTLR);
        val &= ~(0x7 << 6);
        val |= (rp_best << 6);
        hal_mmio_write32(F1C100S_DRAM_BASE + DRAM_SCTLR, val);
        dram_delay_scan(para->timeout_cycles);
    }
    else
    {
        val = hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_SCONR);
        val &= (~(0x1 << 16));
        val &= (~(0x3 << 13));
        hal_mmio_write32(F1C100S_DRAM_BASE + DRAM_SCONR, val);
        rp_best = sdr_readpipe_select(para->base);
        val = hal_mmio_read32(F1C100S_DRAM_BASE + DRAM_SCTLR);
        val &= ~(0x7 << 6);
        val |= (rp_best << 6);
        hal_mmio_write32(F1C100S_DRAM_BASE + DRAM_SCTLR, val);
    }
    return 0;
}

static uint32_t dram_get_dram_size(struct dram_para_t * para)
{
    uint32_t colflag = 10, rowflag = 13;
    uint32_t i = 0;
    uint32_t val1 = 0;
    uint32_t count = 0;
    uint32_t addr1, addr2;

    para->col_width = colflag;
    para->row_width = rowflag;
    dram_para_setup(para);
    dram_scan_readpipe(para);
    /* Detect address-line aliasing rather than trusting a chip name. With a
     * 9-bit column address, the 0x200 and 0x600 test windows resolve to the
     * same physical cells, so the second pattern replaces the first one.
     * This probe is destructive and is safe only during early boot, before
     * any Application data exists in DRAM.
     */
    for(i = 0; i < 32; i++)
    {
        hal_mmio_write32(para->base + 0x200U + i * 4U, 0x11111111U);
        hal_mmio_write32(para->base + 0x600U + i * 4U, 0x22222222U);
    }
    for(i = 0; i < 32; i++)
    {
        val1 = hal_mmio_read32(para->base + 0x200U + i * 4U);
        if(val1 == 0x22222222)
            count++;
    }
    if(count == 32)
    {
        colflag = 9;
    }
    else
    {
        colflag = 10;
    }
    count = 0;
    para->col_width = colflag;
    para->row_width = rowflag;
    dram_para_setup(para);
    if(colflag == 10)
    {
        addr1 = para->base + 0x00400000U;
        addr2 = para->base + 0x00C00000U;
    }
    else
    {
        addr1 = para->base + 0x00200000U;
        addr2 = para->base + 0x00600000U;
    }
    /* Repeat the alias test at a row-address boundary. Aliasing selects a
     * 12-bit row; distinct patterns select a 13-bit row. Together with the
     * detected column width this distinguishes the supported 16/32/64 MiB
     * geometries without an F1C100S/F1C200S compile-time choice.
     */
    for(i = 0; i < 32; i++)
    {
        hal_mmio_write32(addr1 + i * 4U, 0x33333333U);
        hal_mmio_write32(addr2 + i * 4U, 0x44444444U);
    }
    for(i = 0; i < 32; i++)
    {
        val1 = hal_mmio_read32(addr1 + i * 4U);
        if(val1 == 0x44444444)
        {
            count++;
        }
    }
    if(count == 32)
    {
        rowflag = 12;
    }
    else
    {
        rowflag = 13;
    }
    para->col_width = colflag;
    para->row_width = rowflag;
    if(para->row_width != 13)
    {
        para->size = 16;
    }
    else if(para->col_width == 10)
    {
        para->size = 64;
    }
    else
    {
        para->size = 32;
    }
    dram_set_autofresh_cycle(para->clk * 1000000);
    para->access_mode = 0;
    dram_para_setup(para);

    return 0;
}

static int dram_init(struct dram_para_t * para)
{
    uint32_t val = 0;
    uint32_t i;

    hal_mmio_write32(0x01c20800 + 0x24, hal_mmio_read32(0x01c20800 + 0x24) | (0x7 << 12));
    dram_delay(5);
    if(((para->cas) >> 3) & 0x1)
    {
        hal_mmio_write32(0x01c20800 + 0x2c4, hal_mmio_read32(0x01c20800 + 0x2c4) | (0x1 << 23) | (0x20 << 17));
    }
    if((para->clk >= 144) && (para->clk <= 180))
    {
        hal_mmio_write32(0x01c20800 + 0x2c0, 0xaaa);
    }
    if(para->clk >= 180)
    {
        hal_mmio_write32(0x01c20800 + 0x2c0, 0xfff);
    }
    if((para->clk) <= 96)
    {
        val = (0x1 << 0) | (0x0 << 4) | (((para->clk * 2) / 12 - 1) << 8) | (0x1u << 31);
    }
    else
    {
        val = (0x0 << 0) | (0x0 << 4) | (((para->clk * 2) / 24 - 1) << 8) | (0x1u << 31);
    }

    if(para->cas & (0x1 << 4))
    {
        hal_mmio_write32(F1C100S_CCU_BASE + CCU_PLL_DDR0_PAT, 0xd1303333);
    }
    else if(para->cas & (0x1 << 5))
    {
        hal_mmio_write32(F1C100S_CCU_BASE + CCU_PLL_DDR0_PAT, 0xcce06666);
    }
    else if(para->cas & (0x1 << 6))
    {
        hal_mmio_write32(F1C100S_CCU_BASE + CCU_PLL_DDR0_PAT, 0xc8909999);
    }
    else if(para->cas & (0x1 << 7))
    {
        hal_mmio_write32(F1C100S_CCU_BASE + CCU_PLL_DDR0_PAT, 0xc440cccc);
    }
    if(para->cas & (0xf << 4))
    {
        val |= 0x1 << 24;
    }
    hal_mmio_write32(F1C100S_CCU_BASE + CCU_PLL_DDR_CTRL, val);
    hal_mmio_write32(F1C100S_CCU_BASE + CCU_PLL_DDR_CTRL, hal_mmio_read32(F1C100S_CCU_BASE + CCU_PLL_DDR_CTRL) | (0x1 << 20));
    i = para->timeout_cycles;
    while((hal_mmio_read32(F1C100S_CCU_BASE + CCU_PLL_DDR_CTRL) & (1U << 28)) == 0U)
    {
        if (i-- == 0U)
            return 0;
    }
    dram_delay(5);
    hal_mmio_write32(F1C100S_CCU_BASE + CCU_BUS_CLK_GATE0, hal_mmio_read32(F1C100S_CCU_BASE + CCU_BUS_CLK_GATE0) | (0x1 << 14));
    hal_mmio_write32(F1C100S_CCU_BASE + CCU_BUS_SOFT_RST0, hal_mmio_read32(F1C100S_CCU_BASE + CCU_BUS_SOFT_RST0) & ~(0x1 << 14));
    for(i = 0; i < 10; i++)
        continue;
    hal_mmio_write32(F1C100S_CCU_BASE + CCU_BUS_SOFT_RST0, hal_mmio_read32(F1C100S_CCU_BASE + CCU_BUS_SOFT_RST0) | (0x1 << 14));

    val = hal_mmio_read32(0x01c20800 + 0x2c4);
    (para->sdr_ddr == HAL_DRAM_DDR) ? (val |= (0x1 << 16)) : (val &= ~(0x1 << 16));
    hal_mmio_write32(0x01c20800 + 0x2c4, val);

    val = (SDR_T_CAS << 0) | (SDR_T_RAS << 3) | (SDR_T_RCD << 7) | (SDR_T_RP << 10) | (SDR_T_WR << 13) | (SDR_T_RFC << 15) | (SDR_T_XSR << 19) | (SDR_T_RC << 28);
    hal_mmio_write32(F1C100S_DRAM_BASE + DRAM_STMG0R, val);
    val = (SDR_T_INIT << 0) | (SDR_T_INIT_REF << 16) | (SDR_T_WTR << 20) | (SDR_T_RRD << 22) | (SDR_T_XP << 25);
    hal_mmio_write32(F1C100S_DRAM_BASE + DRAM_STMG1R, val);
    dram_para_setup(para);
    dram_check_type(para);

    val = hal_mmio_read32(0x01c20800 + 0x2c4);
    (para->sdr_ddr == HAL_DRAM_DDR) ? (val |= (0x1 << 16)) : (val &= ~(0x1 << 16));
    hal_mmio_write32(0x01c20800 + 0x2c4, val);

    dram_set_autofresh_cycle(para->clk * 1000000);
    dram_scan_readpipe(para);
    dram_get_dram_size(para);

    for(i = 0; i < 128; i++)
    {
        hal_mmio_write32(para->base + 4U * i, para->base + 4U * i);
    }

    for(i = 0; i < 128; i++)
    {
        if(hal_mmio_read32(para->base + 4U * i) != para->base + 4U * i)
            return 0;
    }
    return 1;
}

int hal_dram_init(const struct hal_dram_config *config,
                  uint32_t *detected_size_mb)
{
    struct dram_para_t para;

    if (config == NULL || config->base == 0U ||
        config->base > UINT32_MAX - 0x01000000U ||
        config->clock_hz == 0U || config->clock_hz % 1000000U != 0U ||
        (config->bus_width != 8U && config->bus_width != 16U &&
         config->bus_width != 32U) ||
        (config->banks != 4U && config->banks != 8U) ||
        config->chip_selects == 0U || config->chip_selects > 2U ||
        config->timeout_cycles == 0U || config->type > HAL_DRAM_MDDR)
        return HAL_INVALID;

    para.base = config->base;
    para.size = 0U;
    para.clk = config->clock_hz / 1000000U;
    para.access_mode = config->access_mode;
    para.cs_num = config->chip_selects;
    para.ddr8_remap = config->ddr8_remap;
    para.sdr_ddr = (enum hal_dram_type)config->type;
    para.bwidth = config->bus_width;
    para.col_width = config->column_width;
    para.row_width = config->row_width;
    para.bank_size = config->banks;
    para.cas = config->cas;
    para.timeout_cycles = config->timeout_cycles;

    if(dram_init(&para))
    {
        if (detected_size_mb)
            *detected_size_mb = para.size;
        return HAL_OK;
    }
    return HAL_ERROR;
}
