OUTPUT_FORMAT("elf32-littlearm", "elf32-littlearm", "elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(_start)

/* Define the SRAM start address and size */
SRAM_START_ADDRESS = 0x00000000;
SRAM_SIZE = 36k;            /* F1C100s SRAM is 40KB, But the stack of FEL needs to be preserved */

/* Define address the program runs in DRAM */
RUN_ADDRESS = 0x81F80000;   /* offset to DRAM 31.5MB */

/* Define the stack size */
MIN_STACK_SIZE = 0x100;     /* 256B */
STACK_SIZE = 0x1000;        /* 4KB */

/* Memory Spaces Definitions */
MEMORY
{
    sram  (rwx) : ORIGIN = SRAM_START_ADDRESS, LENGTH = SRAM_SIZE - 32
    share (rwx) : ORIGIN = SRAM_START_ADDRESS + SRAM_SIZE - 32, LENGTH = 32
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
        *spl_start.o (.text .text.*)        /* Startup code */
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

    /* The range of shared memory used for flags,
     * For FEL stash and OTA information sharing.
     */
    .share_range (NOLOAD):
    {
        . = ALIGN(4);
        PROVIDE(__sram_share_range_start = .);
        KEEP(*(.sram_share_range))
        PROVIDE(__sram_share_range_end = .);
        . = ALIGN(4);
    } > share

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

ASSERT(__spl_size <= BOOTLOADER_IMAGE_MAX_SIZE, "bootloader image exceeds configured flash partition")
