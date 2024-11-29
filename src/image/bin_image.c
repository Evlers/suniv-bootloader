/*
 * Copyright (c) 2006-2024 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 */

#include <stdint.h>
#include <kservice.h>
#include "image.h"

extern void sys_mmu_init(void);
extern void sys_spinor_init(void);
extern void sys_spinor_exit(void);
extern void sys_spinor_read(int addr, void * buf, int count);

struct image_file_head
{
    uint32_t reset_addr;
    uint32_t flag;
    uint32_t reserved;
    uint32_t image_size;
};

int nor_flash_bin_image_loader (uint32_t loader_addr, uint32_t run_addr)
{
    void *run_ptr = (void *)run_addr;
    struct image_file_head *h = run_ptr;

    /* read head in images */
    sys_spinor_init();
    sys_spinor_read(loader_addr, h, sizeof(struct image_file_head));
    sys_spinor_exit();

    if (h->flag == 0xAA55AA55)
    {
        kprintf("Image size: %u\r\n", h->image_size);
        kprintf("Copy nor flash 0x%08x to ddr ram 0x%p ...", loader_addr, run_ptr);
        sys_mmu_init();
        sys_spinor_init();
        sys_spinor_read(loader_addr, run_ptr, h->image_size);
        sys_spinor_exit();
        kprintf(" OK\r\n");
    }
    else
    {
        kprintf("Image head error\r\n");
        kprintf("Startup file example:\r\n");
        kprintf("_start:\r\n"
                "    b system_vectors\r\n"
                "    .long 0xaa55aa55\r\n"
                "    .long 0\r\n"
                "    .long image_size\r\n");
        return -1;
    }

    return 0;
}
