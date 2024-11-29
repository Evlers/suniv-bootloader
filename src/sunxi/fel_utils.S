/*
 * Copyright (c) 2006-2024 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 */

.globl save_boot_params
save_boot_params:
    ldr	r0, =shared_data
    str	sp, [r0, #0]
    str	lr, [r0, #4]
    mrs	lr, cpsr				@ Read CPSR
    str	lr, [r0, #8]
    mrc	p15, 0, lr, c1, c0, 0	@ Read CP15 SCTLR Register
    str	lr, [r0, #12]
    mrc	p15, 0, lr, c1, c0, 0	@ Read CP15 Control Register
    str	lr, [r0, #16]
    b	save_boot_params_ret

.globl return_to_fel
return_to_fel:
    mov	sp, r0
    mov	lr, r1
    ldr	r0, =shared_data
    ldr	r1, [r0, #16]
    mcr	p15, 0, r1, c1, c0, 0	@ Write CP15 Control Register
    ldr	r1, [r0, #12]
    mcr	p15, 0, r1, c1, c0, 0	@ Write CP15 SCTLR Register
    ldr	r1, [r0, #8]
    msr	cpsr, r1				@ Write CPSR

    /* Mask interrupts other than USB-OTG */
    ldr r1, =0xFBFFFFFF
    ldr r0, =0x01C20430
    str r1, [r0]

    ldr r1, =0xffff0020
    bx 	r1
    bx	lr
