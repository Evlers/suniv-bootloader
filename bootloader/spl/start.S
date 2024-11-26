/*
 * Copyright (c) 2006-2024 RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 */

.equ MODE_USR,        0x10
.equ MODE_FIQ,        0x11
.equ MODE_IRQ,        0x12
.equ MODE_SVC,        0x13
.equ MODE_ABT,        0x17
.equ MODE_UND,        0x1B
.equ MODE_SYS,        0x1F
.equ MODEMASK,        0x1F
.equ NOINT,           0xC0

/*
 * Exception vector table
 */
.section .text
.code 32

    .global _start
_start:
    /* Boot head information for BROM */
    .long 0xea000016
    .byte 'e', 'G', 'O', 'N', '.', 'B', 'T', '0'
    .long 0, __spl_size
    .byte 'S', 'P', 'L', 2
    .long 0, 0
    .long 0, 0, 0, 0, 0, 0, 0, 0
    .long 0, 0, 0, 0, 0, 0, 0, 0    /* 0x40 - boot params, 0x58 - fel boot type, 0x5c - dram size */

.global _vector
_vector:
    b reset
    ldr pc, _undefined_instruction
    ldr pc, _software_interrupt
    ldr pc, _prefetch_abort
    ldr pc, _data_abort
    ldr pc, _not_used
    ldr pc, _irq
    ldr pc, _fiq

_undefined_instruction:
    .word undefined_instruction
_software_interrupt:
    .word software_interrupt
_prefetch_abort:
    .word prefetch_abort
_data_abort:
    .word data_abort
_not_used:
    .word not_used
_irq:
    .word irq
_fiq:
    .word fiq

/*
 * The actual reset code
 */
.global reset
reset:
    /* Save boot params to 0x00000040 */
    ldr r0, =0x00000040
    str sp, [r0, #0]
    str lr, [r0, #4]
    mrs lr, cpsr
    str lr, [r0, #8]
    mrc p15, 0, lr, c1, c0, 0
    str lr, [r0, #12]
    mrc p15, 0, lr, c1, c0, 0
    str lr, [r0, #16]

    /* Check boot type just for fel */
    mov r0, #0x0
    ldr r1, [r0, #8]
    ldr r2, =0x4c45462e
    cmp r1, r2
    bne 1f
    ldr r1, =0x1
    str r1, [r0, #0x58]
1:  nop

    /* Initial system jtag, clock, ddr add uart */
    bl sys_jtag_init
    bl sys_clock_init
    bl sys_dram_init
    bl sys_uart_init

    /* Boot speed up, leave slower sram */
    adr r0, _start          // Get the start address of the current code
    ldr r1, =_start         // Get the start address of the link
    cmp r0, r1              // Compare the two addresses
    bne _boot               // If the two addresses are the same, they are running in the DDR and can be directly jumped

    /* Copy spl to the ddr ram */
    ldr r0, =0x81F80000
    ldr r1, =_start
    ldr r2, =__spl_size
    bl memcpy

    /* Jump to the ddr address */
    ldr r0, =_boot          // Get the _boot function address of the link
    ldr r1, =_start         // Get the start address of the link
    sub r0, r0, r1          // Calculate the offset value to jump
    ldr r1, =0x81F80000
    add r0, r0, r1          // Calculate the absolute address(ddr) of the _boot (r0 = 0x81F80000 + r0)
    mov pc, r0              // Jump to the _boot function in ddr ram

    /* Enter bootloader */
_boot:
    nop
    bl bootloader
    b   .

    .global return_to_fel
return_to_fel:
    mov r0, #0x4
    mov r1, #'e'
    strb r1, [r0, #0]
    mov r1, #'G'
    strb r1, [r0, #1]
    mov r1, #'O'
    strb r1, [r0, #2]
    mov r1, #'N'
    strb r1, [r0, #3]
    mov r1, #'.'
    strb r1, [r0, #4]
    mov r1, #'F'
    strb r1, [r0, #5]
    mov r1, #'E'
    strb r1, [r0, #6]
    mov r1, #'L'
    strb r1, [r0, #7]
    ldr r0, =0x00000040
    ldr sp, [r0, #0]
    ldr lr, [r0, #4]
    ldr r1, [r0, #16]
    mcr p15, 0, r1, c1, c0, 0
    ldr r1, [r0, #12]
    mcr p15, 0, r1, c1, c0, 0
    ldr r1, [r0, #8]
    msr cpsr, r1
    bx lr

/*
 * Exception handlers
 */
    .align 5
undefined_instruction:
    b   .

    .align 5
software_interrupt:
    b   .

    .align 5
prefetch_abort:
    b   .

    .align 5
data_abort:
    b   .

    .align 5
not_used:
    b   .

    .align 5
irq:
    b   .

    .align 5
fiq:
    b   .

/*
 * The location of section
 */
    .align 4
_image_start:
    .long __image_start
_image_end:
    .long __image_end
_data_start:
    .long __data_start
_data_end:
    .long __data_end
_bss_start:
    .long __bss_start
_bss_end:
    .long __bss_end
_stack_und_end:
    .long __stack_und_end
_stack_abt_end:
    .long __stack_abt_end
_stack_irq_end:
    .long __stack_irq_end
_stack_fiq_end:
    .long __stack_fiq_end
_stack_srv_end:
    .long __stack_srv_end
