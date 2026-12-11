/*
 * Copyright (c) 2024-2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 * 2026-08-11     Evlers       enter FEL before changing the BROM hardware state
 */

.equ BOOT_MAILBOX_FEL_CONTEXT_OFFSET, 32
.equ BOOT_MAILBOX_FEL_REQUEST_OFFSET, 56
.equ RETURN_TO_FEL_MAGIC,         0xAA55AA55
.equ BROM_FEL_ENTRY_LOW,          0x00000020
.equ BROM_FEL_ENTRY_HIGH,         0xFFFF0020
.equ SCTLR_HIGH_VECTORS,          (1 << 13)

.globl save_boot_params
save_boot_params:
    ldr	r0, =boot_mailbox
    str	sp, [r0, #BOOT_MAILBOX_FEL_CONTEXT_OFFSET]
    str	lr, [r0, #BOOT_MAILBOX_FEL_CONTEXT_OFFSET + 4]
    mrs	lr, cpsr				@ Read CPSR
    str	lr, [r0, #BOOT_MAILBOX_FEL_CONTEXT_OFFSET + 8]
    mrc	p15, 0, lr, c1, c0, 0	@ Read CP15 SCTLR Register
    str	lr, [r0, #BOOT_MAILBOX_FEL_CONTEXT_OFFSET + 12]
    b	save_boot_params_ret

/* Check the retained SRAM request before clocks, DRAM, SPI, MMU or display
 * state are changed. Restarting the BROM FEL entry after those changes is not
 * equivalent to a cold FEL boot and can leave USB or SPI unusable. */
.globl check_fel_request
check_fel_request:
    ldr r0, =boot_mailbox
    ldr r1, [r0, #BOOT_MAILBOX_FEL_REQUEST_OFFSET]
    ldr r2, =RETURN_TO_FEL_MAGIC
    cmp r1, r2
    bxne lr

    mov r1, #0
    str r1, [r0, #BOOT_MAILBOX_FEL_REQUEST_OFFSET]

    /* The FEL entry establishes its own stack. Select the low/high BROM alias
     * from the SCTLR state saved immediately on entry from the BROM. */
    ldr r2, [r0, #BOOT_MAILBOX_FEL_CONTEXT_OFFSET + 12]
    tst r2, #SCTLR_HIGH_VECTORS
    ldreq r1, =BROM_FEL_ENTRY_LOW
    ldrne r1, =BROM_FEL_ENTRY_HIGH
    mov r0, #0
    b return_to_fel

.globl return_to_fel
return_to_fel:
    mov	sp, r0
    mov	lr, r1
    ldr	r0, =boot_mailbox
    ldr	r1, [r0, #BOOT_MAILBOX_FEL_CONTEXT_OFFSET + 12]
    mcr	p15, 0, r1, c1, c0, 0	@ Write CP15 SCTLR Register
    ldr	r1, [r0, #BOOT_MAILBOX_FEL_CONTEXT_OFFSET + 8]
    msr	cpsr, r1				@ Write CPSR

    bx	lr
