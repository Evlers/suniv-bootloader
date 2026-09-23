/*
 * Copyright (c) 2006-2024 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 */

#include <stdint.h>
#include <kservice.h>
#include <compiler.h>
#include "board.h"
#include "hal_cache.h"
#include "hal_display.h"
#include "hal_mmu.h"
#include "hal_platform.h"
#include "hal_watchdog.h"
#include "sunxi_image.h"
#include "boot_mailbox.h"
#include "image.h"
#include "flash_partition.h"

#define FEL_REQUEST_MAGIC        0xAA55AA55U

void show_banner (void)
{
    /* \x1b[2J\x1b[;H - ANSI ESC sequence for clear screen */
    kprintf("\x1b[2J\x1b[;H");

    /* https://patorjk.com/software/taag DOS Rebel   coder mini Ansi Shadow*/
    // kprintf("\r\n______  _____  _____  _____\r\n");
    // kprintf("| ___ \\/  _  \\/  _  \\|_   _|\r\n");
    // kprintf("| |_/ /| | | || | | |  | |  \r\n");
    // kprintf("| ___ \\| | | || | | |  | |  \r\n");
    // kprintf("| |_/ /\\ \\_/ /\\ \\_/ /  | |  \r\n");
    // kprintf("\\____/  \\___/  \\___/   \\_/  \r\n");
    kprintf(" █████╗ ██╗     ██╗     ██╗    ██╗██╗███╗   ██╗███╗   ██╗███████╗██████╗ \r\n");
    kprintf("██╔══██╗██║     ██║     ██║    ██║██║████╗  ██║████╗  ██║██╔════╝██╔══██╗ \r\n");
    kprintf("███████║██║     ██║     ██║ █╗ ██║██║██╔██╗ ██║██╔██╗ ██║█████╗  ██████╔╝ \r\n");
    kprintf("██╔══██║██║     ██║     ██║███╗██║██║██║╚██╗██║██║╚██╗██║██╔══╝  ██╔══██╗ \r\n");
    kprintf("██║  ██║███████╗███████╗╚███╔███╔╝██║██║ ╚████║██║ ╚████║███████╗██║  ██║ \r\n");
    kprintf("╚═╝  ╚═╝╚══════╝╚══════╝ ╚══╝╚══╝ ╚═╝╚═╝  ╚═══╝╚═╝  ╚═══╝╚══════╝╚═╝  ╚═╝ \r\n");

    kprintf("------------------------------------------------\r\n");
    kprintf("  Allwinner F Series (SUNIV) Bootloader v%s \r\n", CONFIG_BOOT_VERSION_STRING);
    kprintf("  %s %s     ", __DATE__, __TIME__);
#if defined(__ARMCC_VERSION)
    kprintf("  ARM CLANG %u", __ARMCC_VERSION);
#elif defined(__ICCARM__)
    kprintf("  IAR %u", __VER__);
#elif defined(__GNUC__)
    kprintf("  GCC %u.%u.%u", __GNUC__, __GNUC_MINOR__, __GNUC_PATCHLEVEL__);
#else
    kprintf("UNKNOWN CC");
#endif
    kprintf("\r\n");
    kprintf("------------------------------------------------\r\n");
}

static void jump_to_image(uint32_t run_addr)
{
    void *run_ptr = (void*)run_addr;
    void (*jump)(void) = run_ptr;
    jump();
}

static void request_fel_reboot(void)
{
    kprintf("Resetting into FEL mode\r\n");
    (void)hal_uart_wait_tx_done(hal_platform_console());

    /* The reset preserves the SRAM request. The next Bootloader entry handles
     * it before touching clocks or peripherals, then enters the BROM FEL code. */
    boot_mailbox.return_to_fel = FEL_REQUEST_MAGIC;
    hal_watchdog_restart();
}

int main(void)
{
    static const struct hal_mmu_region mmu_regions[] = {
        { 0x00000000U, 0x00000000U, 0x80000000U, 0U },
        { 0x80000000U, 0x80000000U, 0x80000000U, 0U },
#if defined(CONFIG_BOOT_SOC_F1C200S)
        { 0x80000000U, 0x80000000U, 64U * 1024U * 1024U, 3U },
#else
        { 0x80000000U, 0x80000000U, 32U * 1024U * 1024U, 3U },
#endif
    };
    const struct hal_mmu_config mmu = {
#if defined(CONFIG_BOOT_SOC_F1C200S)
        0x83FF0000U,
#else
        0x81FF0000U,
#endif
        mmu_regions,
        sizeof(mmu_regions) / sizeof(mmu_regions[0]),
    };
    struct flash_partition_table partition_table;
    const struct flash_partition *application;
#ifdef CONFIG_BOOT_USING_LOGO
    const struct flash_partition *logo;
#endif
    uint32_t image_size = 0;

    board_init();
    show_banner();

    if (hal_mmu_init(&mmu) != HAL_OK)
        request_fel_reboot();

    if (nor_flash_init() != HAL_OK)
        request_fel_reboot();
    if (flash_partition_table_load(&partition_table))
    {
        nor_flash_exit();
        request_fel_reboot();
    }

#ifdef CONFIG_BOOT_USING_LOGO
    logo = flash_partition_find_subtype(
        &partition_table, FLASH_LAYOUT_SUBTYPE_LOGO);
    if (logo != NULL)
        hal_display_show_boot_logo(logo->offset, logo->size);
#endif

    application = flash_partition_find_bootable_app(&partition_table);
    if (application == NULL)
    {
        kprintf("No bootable application partition\r\n");
        nor_flash_exit();
        request_fel_reboot();
    }

    if (nor_flash_bin_image_loader(application->offset, application->load_address,
                                   application->size, &image_size))
    {
        nor_flash_exit();
        request_fel_reboot();
    }
    nor_flash_exit();

    hal_cpu_dcache_clean((void *)application->load_address, image_size);
    hal_cpu_icache_invalidate((void *)application->load_address, image_size);

    /* jump to image */
    kprintf("Starting Images..\r\n");
    jump_to_image(application->load_address);
}
