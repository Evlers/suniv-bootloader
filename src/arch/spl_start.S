/*
 * Copyright(c) 2007-2023 Jianjun Jiang <8192542@qq.com>
 * Modifications Copyright (c) 2024-2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 *
 * Derived from the xboot F1C100S startup code. The boot flow, relocation,
 * platform initialization, stack layout, and FEL handling are local changes.
 * See LICENSES/xboot-MIT.txt for the complete upstream license notice.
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

.macro save_regs
	str lr, [sp, #-4]
	mrs lr, spsr_all
	str lr, [sp, #-8]
	str r1, [sp, #-12]
	str r0, [sp, #-16]
	mov r0, sp
	mrs lr, cpsr_all
	and lr, lr, #~(0x1f)
	orr lr, lr, #0x13
	msr cpsr_c, lr
	ldr r1, [r0, #-4]
	str r1, [sp, #-4]!
	ldr r1, [r0, #-8]
	str r1, [sp, #-(4*16)]
	ldr r1, [r0, #-12]
	ldr r0, [r0, #-16]
	stmdb sp, {r0-r14}^
	sub sp, sp, #(4*16)
	ldr r4, [sp]
	and r0, r4, #0x1f
	cmp r0, #0x10
	beq 10f
	cmp r0, #0x13
	beq 11f
	b .
11:	add r1, sp, #(4*17)
	str r1, [sp, #(4*14)]
	str lr, [sp, #(4*15)]
10:	add r1, sp, #(4*17)
	str r1, [sp, #-4]!
	mov r0, sp
.endm

.macro restore_regs
	mov r12, sp
	ldr sp, [r12], #4
	ldr r1, [r12], #4
	msr spsr_cxsf, r1
	and r0, r1, #0x1f
	cmp r0, #0x10
	beq 20f
	cmp r0, #0x13
	beq 21f
	b .
20:	ldr lr, [r12, #(4*15)]
	ldmia r12, {r0-r14}^
	movs pc, lr
21:	ldm r12, {r0-r15}^
	mov r0, r0
.endm

.arm
.globl _start
.text

_start:
    b reset

    .align 5
_vector:
    ldr pc, _reset
    ldr pc, _undefined_instruction
    ldr pc, _software_interrupt
    ldr pc, _prefetch_abort
    ldr pc, _data_abort
    ldr pc, _not_used
    ldr pc, _irq
    ldr pc, _fiq

_reset:
    .word reset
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
    /* Save the BROM context in the mailbox before checking the request */
    b save_boot_params

.global save_boot_params_ret
save_boot_params_ret:

    /* A retained FEL request must be handled before any hardware init. */
    bl check_fel_request

    /* The BROM stack may be outside the reliable 32 KiB SRAM window.
     * Switch normal boot to the linker-managed SRAM stack before calling C. */
    mrs r0, cpsr
    bic r0, r0, #MODEMASK
    orr r0, r0, #MODE_SVC|NOINT
    msr cpsr_cxsf, r0
    ldr sp, =__stack_svc_end

    /* Initialize debug pins, clocks and DRAM through the platform HAL. */
    bl hal_platform_early_init

    /* Boot speed up, leave slower sram */
    adr r0, _start          // Get the start address of the current code
    ldr r1, =_start         // Get the start address of the link
    cmp r0, r1              // Compare the two addresses
    bne _startup            // If the two addresses are the same, they are running in the DDR and can be directly jumped

    /* Copy spl(with boot file head) to the ddr ram */
    ldr r0, =__spl_run_address
    ldr r1, =__spl_start
    ldr r2, =__spl_size
    bl memcpy

    /* Jump to the ddr address */
    ldr r0, =_startup       // Get the _startup function address of the link
    ldr r1, =__spl_start    // Match the source base copied to __spl_run_address
    sub r0, r0, r1          // Calculate the offset value to jump
    ldr r1, =__spl_run_address
    add r0, r0, r1          // Calculate the absolute address(ddr) of the _startup (r0 = __spl_run_address + r0)
    mov pc, r0              // Jump to the _startup function in ddr ram

_startup:
    nop

    /* Enter svc mode and mask interrupts */
	mrs r0, cpsr
	bic r0, r0, #0x1f
	orr r0, r0, #0xd3
	msr cpsr, r0

    /* Set vector to the low address */
	mrc p15, 0, r0, c1, c0, 0
	bic r0, #(1<<13)
	mcr p15, 0, r0, c1, c0, 0

    /* Copy vector to the correct address */
    adr r0, _vector
    mrc p15, 0, r2, c1, c0, 0
    ands r2, r2, #(1 << 13)
    ldreq r1, =0x00000000
    ldrne r1, =0xffff0000
    ldmia r0!, {r2-r8, r10}
    stmia r1!, {r2-r8, r10}
    ldmia r0!, {r2-r8, r10}
    stmia r1!, {r2-r8, r10}

    /* Prepare interrupt and watchdog state through the platform HAL. */
    bl hal_platform_runtime_prepare

    /* init stack */
    bl stack_setup

    /* clear bss */
    mov     r0, #0
    ldr     r1, =__bss_start
    ldr     r2, =__bss_end

bss_clear_loop:
    cmp     r1, r2
    strlo   r0, [r1], #4
    blo     bss_clear_loop

    bl main
    b   .

stack_setup:
    /* Setup Stack for each mode */
    mrs     r0, cpsr
    bic     r0, r0, #MODEMASK

    orr     r1, r0, #MODE_UND|NOINT
    msr     cpsr_cxsf, r1
    ldr     sp, =__stack_und_end

    orr     r1, r0, #MODE_ABT|NOINT
    msr     cpsr_cxsf, r1
    ldr     sp, =__stack_abt_end

    orr     r1, r0, #MODE_IRQ|NOINT
    msr     cpsr_cxsf, r1
    ldr     sp, =__stack_irq_end

    orr     r1, r0, #MODE_FIQ|NOINT
    msr     cpsr_cxsf, r1
    ldr     sp, =__stack_fiq_end

    orr     r1, r0, #MODE_SYS|NOINT
    msr     cpsr_cxsf,r1
    ldr     sp, =__stack_sys_end

    orr     r1, r0, #MODE_SVC|NOINT
    msr     cpsr_cxsf, r1
    ldr     sp, =__stack_svc_end

    bx      lr

/*
 * Exception handlers
 */
    .align 5
undefined_instruction:
	sub lr, lr, #4
	save_regs
	bl arm32_do_undefined_instruction
	restore_regs

    .align 5
software_interrupt:
    sub lr, lr, #4
	save_regs
    bl arm32_do_software_interrupt
    restore_regs

    .align 5
prefetch_abort:
    sub lr, lr, #4
	save_regs
    bl arm32_do_prefetch_abort
    restore_regs

    .align 5
data_abort:
    sub lr, lr, #8
	save_regs
    bl arm32_do_data_abort
    restore_regs

    .align 5
not_used:
    b   .

    .align 5
irq:
    sub lr, lr, #4
	save_regs
    bl arm32_do_irq
    restore_regs

    .align 5
fiq:
    sub lr, lr, #4
	save_regs
    bl arm32_do_fiq
    restore_regs
