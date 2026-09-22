/*
 * Copyright (c) 2006-2024 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 */

#ifndef _SHARED_DATA_H_
#define _SHARED_DATA_H_

#include <stdint.h>

struct shared_data
{
    struct
    {
        uint32_t sp;
        uint32_t lr;
        uint32_t cpsr;
        uint32_t sctlr;
        uint32_t vbar;
        uint32_t cr;
    } fel_stash;                /* save the context of the fel */
    uint32_t return_to_fel;     /* write AA55AA55 bootloader will enters FEL mode */
    uint32_t dram_size_cache;   /* tagged DRAM size retained across warm starts */
};

extern struct shared_data shared_data;

#endif /* _SHARED_DATA_H_ */
