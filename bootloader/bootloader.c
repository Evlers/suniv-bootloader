/*
 * Copyright (c) 2006-2024 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 */

#include <stdint.h>
#include <kservice.h>

#define IMAGE_FLASH_ADDR            (0x0000A000)
#define IMAGE_RUN_ADDR              (0x80000000)

extern unsigned char __image_start[];

struct app_head
{
    uint32_t reset_addr;
    uint32_t flag;
    uint32_t reserved;
    uint32_t image_size;
};

extern void return_to_fel(void);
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

static int get_boot_device(void)
{
    uint32_t *t = (void *)__image_start;

    if (t[0] == 0x1)
        return BOOT_DEVICE_FEL;

    return BOOT_DEVICE_SPI;
}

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
    if (t == BOOT_DEVICE_FEL)
    {
        kprintf("Boot to FEL mode\r\n");
        return_to_fel();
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
			return_to_fel();
		}
    }
    else if(t == BOOT_DEVICE_MMC)
    {
        kprintf("MMC no supports\r\n");
        return_to_fel();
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

    /* loading image to runing address */
    loading_images(run_addr, get_boot_device());

    /* clean dcache */
    mmu_clean_dcache((uint32_t)run_addr, CACHE_LINE_SIZE);

    /* jump to image */
    kprintf("Starting Images..\r\n");
    jump();
}
