/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 *
 * Bootloader linker script.
 */

OUTPUT_FORMAT("elf32-littlearm", "elf32-littlearm", "elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(_start)

/* Define the SRAM start address and size */
SRAM_START_ADDRESS = 0x00000000;
SRAM_SIZE = 32k;            /* Low 32 KiB window loaded and executed by the BROM */

/* The boot mailbox lives in the separate SRAM window above 0x8800, which is
 * not touched by DEFE/display.  xfel's FEL payloads and SPI staging buffers
 * also cover this range, so the bootloader validates and reinitializes it.
 */
MAILBOX_ADDRESS = 0xB000;
MAILBOX_SIZE = 64;

/* The Bootloader enters in SRAM, then copies its loadable image to this DRAM
 * address. Keeping it inside the lowest 32 MiB supports both detected parts.
 */
RUN_ADDRESS = 0x81F80000;   /* offset to DRAM 31.5MB */

/* ARM short-descriptor translation tables contain 4096 32-bit entries and
 * therefore occupy, and must be aligned to, 16 KiB.
 */
MMU_TTB_SIZE = 16k;

/* Define the stack size */
MIN_STACK_SIZE = 0x100;     /* 256B */
STACK_SIZE = 0x1000;        /* 4KB */

/* Memory Spaces Definitions */
MEMORY
{
    sram  (rwx) : ORIGIN = SRAM_START_ADDRESS, LENGTH = SRAM_SIZE
    mbox  (rw)  : ORIGIN = MAILBOX_ADDRESS, LENGTH = MAILBOX_SIZE
}

SECTIONS
{
    /* Code and read-only data sections */
    . = ALIGN(4);
    .text :
    {
        PROVIDE(__image_start = .);
        PROVIDE(__spl_start = .);
        KEEP(*(.boot0_head))                /* Boot header information */
        *spl_start* (.text .text.*)         /* Startup code, any object suffix */
        *(.text .text.*)                    /* remaining code */
        *(.note.gnu.build-id)
    } > sram

    /* Data that needs to be initialized (the data section needs to be loaded) */
    . = ALIGN(16);
    .data :
    {
        *(.rodata .rodata.*)                /* read-only data (constants) */
        *(.data .data.*)                    /* read-write data (variable that needs to be initialized) */
    } > sram

    /* The preceding section are all required to be loaded,
     * and the spl size and loading address are calculated here.
     */
    PROVIDE(__spl_end = .);
    PROVIDE(__spl_size = __spl_end - __spl_start);
    PROVIDE(__spl_run_address = RUN_ADDRESS);
    /* Place the table after the relocated text/data image. BSS and stacks stay
     * in SRAM and therefore are intentionally not part of __spl_size.
     */
    MMU_TTB_ADDRESS = ALIGN(RUN_ADDRESS + __spl_size, MMU_TTB_SIZE);
    PROVIDE(__mmu_ttb_address = MMU_TTB_ADDRESS);
    PROVIDE(__boot_runtime_start = RUN_ADDRESS);
    PROVIDE(__boot_runtime_end = MMU_TTB_ADDRESS + MMU_TTB_SIZE);
    /* The exported interval is used to reject an Application load range that
     * would overwrite the executing Bootloader or its active MMU table.
     */
    ASSERT(MMU_TTB_ADDRESS + MMU_TTB_SIZE <= 0x82000000,
           "Bootloader and MMU table exceed minimum supported DRAM")

    /* .bss section which is used for uninitialized data */
    .bss (NOLOAD):
    {
        . = ALIGN(4);
        PROVIDE(__bss_start = .);
        *(.bss .bss.*)
        *(COMMON)
        . = ALIGN(4);
        PROVIDE(__bss_end = .);
    } > sram

    /* Bootloader/application mailbox: retained boot state, FEL context,
     * reboot request and detected DRAM size.
     */
    .boot_mailbox (NOLOAD):
    {
        . = ALIGN(4);
        PROVIDE(__boot_mailbox_start = .);
        KEEP(*(.boot_mailbox))
        PROVIDE(__boot_mailbox_end = .);
        . = ALIGN(4);
    } > mbox
    ASSERT(SIZEOF(.boot_mailbox) == MAILBOX_SIZE, "Unexpected boot mailbox size")

    /* Stack section */
    .stack :
    {
        . = ALIGN(16);
        /* UND stack section */
        __stack_und_start = .;
        . += MIN_STACK_SIZE;
        __stack_und_end = .;
        /* ABT stack section */
        __stack_abt_start = .;
        . += MIN_STACK_SIZE;
        __stack_abt_end = .;
        /* IRQ stack section */
        __stack_irq_start = .;
        . += MIN_STACK_SIZE;
        __stack_irq_end = .;
        /* FIQ stack section */
        __stack_fiq_start = .;
        . += MIN_STACK_SIZE;
        __stack_fiq_end = .;
        /* SYS stack section */
        __stack_sys_start = .;
        . += MIN_STACK_SIZE;
        __stack_sys_end = .;
        /* SVC stack section */
        __stack_svc_start = .;
        . += STACK_SIZE;
        __stack_svc_end = .;
    } > sram

    . = ALIGN(4);
    _end = . ;
}
