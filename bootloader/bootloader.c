/*
 * Copyright (c) 2006-2024 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 */

#include <stdint.h>
#include <kservice.h>
#include "io.h"
#include "arm32.h"
#include "sunxi_image.h"

#define IMAGE_FLASH_ADDR            (0x0000A000)
#define IMAGE_RUN_ADDR              (0x80000000)

extern unsigned char __image_start[];
extern unsigned char __spl_start[];
extern unsigned char _start[];

struct app_head
{
    uint32_t reset_addr;
    uint32_t flag;
    uint32_t reserved;
    uint32_t image_size;
};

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
};

struct shared_data shared_data __attribute__((section(".sram_share_range")));

/* return_to_fel() - Return to BROM from SPL
 *
 * This returns back into the BROM after U-Boot SPL has performed its initial
 * init. It uses the provided lr and sp to do so.
 *
 * @lr:		BROM link register value (return address)
 * @sp:		BROM stack pointer
 */
void return_to_fel(uint32_t lr, uint32_t sp);

extern void wait_uart_fifo_empty(void);
extern void sys_mmu_init(void);
extern void sys_spinor_init(void);
extern void sys_spinor_exit(void);
extern void sys_spinor_read(int addr, void * buf, int count);

typedef enum
{
    BOOT_DEVICE_FEL = 0,
    BOOT_DEVICE_SPI = 1,
    BOOT_DEVICE_MMC = 2,
} boot_type;

#define CACHE_LINE_SIZE     32
static void mmu_clean_dcache(uint32_t buffer, uint32_t size)
{
    unsigned int ptr;

    ptr = buffer & ~(CACHE_LINE_SIZE - 1);

    while (ptr < buffer + size)
    {
        asm volatile("mcr p15, 0, %0, c7, c10, 1": :"r"(ptr));

        ptr += CACHE_LINE_SIZE;
    }
}

static void loading_images (void *run_addr, boot_type t)
{
    if (shared_data.return_to_fel == 0xAA55AA55)
    {
        // kprintf("[%p %08x] Request to return FEL.\r\n", &shared_data.return_to_fel, shared_data.return_to_fel);
        goto __fel;
    }

    if (t == BOOT_DEVICE_FEL)
    {
        __fel:
        kprintf("Boot to FEL mode\r\n");
        // kprintf("[%p]Returning to FEL sp=0x%08x, lr=0x%08x\r\n ",
        //         &shared_data.fel_stash, shared_data.fel_stash.sp, shared_data.fel_stash.lr);
        wait_uart_fifo_empty();
        shared_data.return_to_fel = 0;
        return_to_fel(shared_data.fel_stash.sp, shared_data.fel_stash.lr);
    }
    else if(t == BOOT_DEVICE_SPI)
    {
        struct app_head *h = run_addr;
        kprintf("Boot to SPI mode\r\n");

        /* read head in images */
		sys_spinor_init();
		sys_spinor_read(IMAGE_FLASH_ADDR, h, sizeof(struct app_head));
		sys_spinor_exit();

		if (h->flag == 0xAA55AA55)
        {
            kprintf("Image size: %u\r\n", h->image_size);
			kprintf("Copy flash 0x%08x to ddr ram 0x%p ...", IMAGE_FLASH_ADDR, run_addr);
            sys_mmu_init();
			sys_spinor_init();
			sys_spinor_read(IMAGE_FLASH_ADDR, run_addr, h->image_size);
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
            goto __fel;
		}
    }
    else if(t == BOOT_DEVICE_MMC)
    {
        kprintf("MMC no supports\r\n");
        goto __fel;
    }
}

void show_logo (void)
{
    /* https://patorjk.com/software/taag */
    kprintf("\r\n______  _____  _____  _____\r\n");
    kprintf("| ___ \\/  _  \\/  _  \\|_   _|\r\n");
    kprintf("| |_/ /| | | || | | |  | |  \r\n");
    kprintf("| ___ \\| | | || | | |  | |  \r\n");
    kprintf("| |_/ /\\ \\_/ /\\ \\_/ /  | |  \r\n");
    kprintf("\\____/  \\___/  \\___/   \\_/  \r\n");
}

void bootloader(void)
{
    void *run_addr = (void*)IMAGE_RUN_ADDR;
    void (*jump)(void) = run_addr;

    show_logo();
    kprintf("\r\nBootloader (%s %s)\r\n", __DATE__, __TIME__);

    /* print file head and ddr size */
    // struct boot_file_head *h = (struct boot_file_head *)0x81F80000;
    // uint32_t dram_size = h->string_pool[12] & 0x00FFFFFF;

    // kprintf("DDR RAM Size: %dMB\r\n", dram_size);

    // for (uint32_t i = 0; i < sizeof(struct boot_file_head); i ++)
    // {
    //     uint8_t data = *(uint8_t *)(0x81F80000 + i);
    //     if ((!(i % 16) && i != 0))
    //     {
    //         kprintf("\r\n");
    //     }
    //     kprintf("%02x ", data);
    // }
    // kprintf("\r\n");

    /* loading image to runing address */
    loading_images(run_addr, BOOT_DEVICE_SPI);

    /* clean dcache */
    mmu_clean_dcache((uint32_t)run_addr, CACHE_LINE_SIZE);

    /* jump to image */
    kprintf("Starting Images..\r\n");
    jump();
}
