/*
 * Copyright (c) 2024-2026 Evlers
 *
 * SPDX-License-Identifier: MIT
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
#include "boot_mailbox.h"
#include "image.h"
#include "flash_partition.h"
#include "container_image.h"
#include "bootloader_version.h"

#define FEL_REQUEST_MAGIC        SUNIV_BOOT_MAILBOX_FEL_MAGIC
#define BYTES_PER_MIB            (1024U * 1024U)

extern unsigned char __mmu_ttb_address[];
extern unsigned char __boot_runtime_start[];
extern unsigned char __boot_runtime_end[];

#ifndef CONFIG_BOOT_USING_PARTITION_TABLE
static const struct flash_partition fixed_application_partition = {
    "application",
    FLASH_PARTITION_TYPE_APP,
    FLASH_PARTITION_SUBTYPE_FACTORY,
    FLASH_PARTITION_FLAG_BOOTABLE,
    CONFIG_BOOT_APPLICATION_OFFSET,
    CONFIG_BOOT_APPLICATION_MAX_SIZE,
    CONFIG_BOOT_APPLICATION_LOAD_ADDRESS,
};

#ifdef CONFIG_BOOT_USING_LOGO
static const struct flash_partition fixed_logo_partition = {
    "bootlogo",
    FLASH_PARTITION_TYPE_DATA,
    FLASH_PARTITION_SUBTYPE_LOGO,
    0U,
    CONFIG_BOOT_LOGO_FLASH_OFFSET,
    CONFIG_BOOT_LOGO_MAX_SIZE,
    0U,
};
#endif
#endif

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
    kprintf("  Allwinner F Series (SUNIV) Bootloader v%s \r\n",
            BOOTLOADER_VERSION_STRING);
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
    boot_mailbox.fel_request = FEL_REQUEST_MAGIC;
    hal_cpu_dcache_clean((void *)&boot_mailbox.fel_request,
                         sizeof(boot_mailbox.fel_request));
    hal_watchdog_restart();
}

static int application_overlaps_boot_runtime(
    const struct flash_partition *application)
{
    /* flash_partition_application_valid() is called first, so this addition
     * has already been proven not to overflow and to remain inside DRAM. Use
     * the partition capacity rather than the current image length: the loader
     * may legally consume any byte in that configured destination range.
     */
    uint32_t application_end = application->load_address + application->size;
    uint32_t boot_start = (uint32_t)__boot_runtime_start;
    uint32_t boot_end = (uint32_t)__boot_runtime_end;

    return application->load_address < boot_end && boot_start < application_end;
}

#ifdef CONFIG_BOOT_USING_LOGO
static int boot_logo_framebuffer_valid(
    const struct flash_partition *application)
{
    uint32_t framebuffer_start = CONFIG_BOOT_FRAMEBUFFER_ADDR;
    uint32_t framebuffer_size =
        CONFIG_BOOT_LCD_WIDTH * CONFIG_BOOT_LCD_HEIGHT *
        (CONFIG_BOOT_LCD_BIT_DEPTH / 8U);
    uint32_t framebuffer_end;
    uint32_t application_end = application->load_address + application->size;
    uint32_t boot_start = (uint32_t)__boot_runtime_start;
    uint32_t boot_end = (uint32_t)__boot_runtime_end;

    /* Host-side validation catches normal configuration errors. Keep this
     * runtime guard because the partition table is untrusted flash input and
     * may select an Application range that was not produced by this build.
     */
    if ((framebuffer_start & 1U) != 0U || framebuffer_size == 0U ||
        framebuffer_start > UINT32_MAX - framebuffer_size)
        return 0;
    framebuffer_end = framebuffer_start + framebuffer_size;
    if ((framebuffer_start < boot_end && boot_start < framebuffer_end) ||
        (framebuffer_start < application_end &&
         application->load_address < framebuffer_end))
        return 0;
    return 1;
}
#endif

int main(void)
{
    uint32_t dram_size_mb = hal_platform_dram_size_mb();
    uint32_t dram_size = dram_size_mb * BYTES_PER_MIB;
    struct hal_mmu_region mmu_regions[] = {
        { 0x00000000U, 0x00000000U, 0x80000000U, 0U },
        { 0x80000000U, 0x80000000U, 0x80000000U, 0U },
        { BOOT_BOARD_DRAM_BASE, BOOT_BOARD_DRAM_BASE, dram_size, 3U },
    };
    const struct hal_mmu_config mmu = {
        /* The linker keeps the 16 KiB table immediately after the relocated
         * Bootloader image, rather than reserving an unrelated fixed address.
         */
        (uint32_t)__mmu_ttb_address,
        mmu_regions,
        sizeof(mmu_regions) / sizeof(mmu_regions[0]),
    };
#ifdef CONFIG_BOOT_USING_PARTITION_TABLE
    struct flash_partition_table partition_table;
#endif
    const struct flash_partition *application;
#ifdef CONFIG_BOOT_USING_LOGO
    const struct flash_partition *logo;
#endif
    uint32_t image_size = 0;
    uint32_t entry_addr = 0;

    board_init();
    show_banner();

    if (dram_size_mb != 32U && dram_size_mb != 64U)
    {
        kprintf("Unsupported DRAM size: %u MiB\r\n", dram_size_mb);
        request_fel_reboot();
    }
    kprintf("Detected DRAM: %u MiB\r\n", dram_size_mb);

    if (hal_mmu_init(&mmu) != HAL_OK)
        request_fel_reboot();

    if (nor_flash_init() != HAL_OK)
        request_fel_reboot();
#ifdef CONFIG_BOOT_USING_PARTITION_TABLE
    if (flash_partition_table_load(&partition_table, BOOT_BOARD_DRAM_BASE,
                                   dram_size))
    {
        nor_flash_exit();
        request_fel_reboot();
    }
#else
    application = &fixed_application_partition;
#ifdef CONFIG_BOOT_USING_LOGO
    logo = &fixed_logo_partition;
#endif
#endif

#ifdef CONFIG_BOOT_USING_LOGO
#ifdef CONFIG_BOOT_USING_PARTITION_TABLE
    logo = flash_partition_find_subtype(
        &partition_table, FLASH_PARTITION_SUBTYPE_LOGO);
#endif
#endif

#ifdef CONFIG_BOOT_USING_PARTITION_TABLE
    application = flash_partition_find_bootable_app(&partition_table);
    if (application == NULL)
    {
        kprintf("No bootable application partition\r\n");
        nor_flash_exit();
        request_fel_reboot();
    }
#endif

    if (!flash_partition_application_valid(application,
                                           BOOT_BOARD_DRAM_BASE, dram_size))
    {
        kprintf("Application load range is outside detected DRAM\r\n");
        nor_flash_exit();
        request_fel_reboot();
    }
    /* The partition table is untrusted flash input. A range may be valid DRAM
     * yet still destroy the Bootloader before it can jump to the Application.
     */
    if (application_overlaps_boot_runtime(application))
    {
        kprintf("Application load range overlaps Bootloader runtime\r\n");
        nor_flash_exit();
        request_fel_reboot();
    }

#ifdef CONFIG_BOOT_USING_LOGO
    if (logo != NULL)
    {
        if (!boot_logo_framebuffer_valid(application))
        {
            kprintf("Boot Logo framebuffer overlaps a live memory range\r\n");
            nor_flash_exit();
            request_fel_reboot();
        }
        hal_display_show_boot_logo(logo->offset, logo->size);
    }
#endif

    entry_addr = application->load_address;

#if defined(CONFIG_BOOT_CONTAINER_IMAGE)
    if (nor_flash_container_image_loader(application->offset,
                                         application->load_address,
                                         application->size, &image_size,
                                         &entry_addr))
#else
    if (nor_flash_bin_image_loader(application->offset,
                                   application->load_address,
                                   application->size, &image_size))
#endif
    {
        nor_flash_exit();
        request_fel_reboot();
    }
    nor_flash_exit();

    /* The application image is loaded at load_address; the entry may be inside it. */
    hal_cpu_dcache_clean((void *)application->load_address, image_size);
    hal_cpu_icache_invalidate((void *)application->load_address, image_size);

    /* SRAM survives a watchdog reset. The magic and version validate the
     * whole boot_record block; the flags word says which features are live,
     * so the application can decide whether attempts is meaningful.
     */
    if (boot_mailbox.boot_record.magic != SUNIV_BOOT_MAILBOX_MAGIC ||
        boot_mailbox.boot_record.version != SUNIV_BOOT_RECORD_VERSION)
    {
        boot_mailbox.boot_record.magic = SUNIV_BOOT_MAILBOX_MAGIC;
        boot_mailbox.boot_record.version = SUNIV_BOOT_RECORD_VERSION;
        boot_mailbox.boot_record.flags = 0U;
        boot_mailbox.boot_record.attempts = 0U;
    }

#if defined(CONFIG_BOOT_USING_WATCHDOG)
    boot_mailbox.boot_record.flags |= SUNIV_BOOT_RECORD_FLAG_WATCHDOG;
    if (boot_mailbox.boot_record.attempts >= 3U)
    {
        kprintf("Watchdog reset loop: %u consecutive boots; staying in FEL\r\n",
                boot_mailbox.boot_record.attempts);
        /* Clear the counter before entering FEL so a later reset starts a
         * fresh sequence instead of trapping the board in FEL forever. */
        boot_mailbox.boot_record.attempts = 0U;
        hal_cpu_dcache_clean((void *)&boot_mailbox, sizeof(boot_mailbox));
        request_fel_reboot();
    }

    /* Record the boot attempt before the application can confirm it, then arm
     * the watchdog last: everything above this point must fit in the timeout
     * after the jump. */
    boot_mailbox.boot_record.attempts++;
#else
    boot_mailbox.boot_record.flags &= ~SUNIV_BOOT_RECORD_FLAG_WATCHDOG;
#endif

    hal_cpu_dcache_clean((void *)&boot_mailbox, sizeof(boot_mailbox));
#if defined(CONFIG_BOOT_USING_WATCHDOG)
    hal_watchdog_start(CONFIG_BOOT_WATCHDOG_TIMEOUT_MS);
#endif

    /* jump to image */
    kprintf("Starting Images..\r\n");
    jump_to_image(entry_addr);
}
