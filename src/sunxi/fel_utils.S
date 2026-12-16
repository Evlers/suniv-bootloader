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

#include "boot_mailbox.h"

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
    ldr r2, [r0, #BOOT_MAILBOX_FEL_CHECK_OFFSET]

    /* Consume even rejected requests. Repairing a damaged record later
     * must never arm an old pair for the following reset. No stack yet.
     */
    mov r3, #0
    str r3, [r0, #BOOT_MAILBOX_FEL_CHECK_OFFSET]
    str r3, [r0, #BOOT_MAILBOX_FEL_REQUEST_OFFSET]
    ldr r3, =SUNIV_BOOT_MAILBOX_FEL_MAGIC
    cmp r1, r3
    bxne lr
    ldr r3, =SUNIV_BOOT_MAILBOX_FEL_CHECK
    cmp r2, r3
    bxne lr

    /* Require the independent boot record even if xfel copied both
     * request literals into SRAM. No stack, BSS or DRAM is available.
     */
    ldr r1, [r0]
    ldr r2, =SUNIV_BOOT_MAILBOX_MAGIC
    cmp r1, r2
    bxne lr
    ldr r1, [r0, #BOOT_RECORD_VERSION_OFFSET]
    cmp r1, #SUNIV_BOOT_RECORD_VERSION
    bxne lr

    /* Reflected CRC-32/IEEE over seven little-endian words, equivalent
     * to crc32_calculate(). Preserve r0 and the caller's link register.
     */
    mvn r1, #0
    mov r2, #0
    ldr ip, =0xedb88320
1:
    ldr r3, [r0, r2]
    eor r1, r1, r3
    mov r3, #32
2:
    movs r1, r1, lsr #1
    eorcs r1, r1, ip
    subs r3, r3, #1
    bne 2b
    add r2, r2, #4
    cmp r2, #BOOT_RECORD_CRC_OFFSET
    blo 1b
    mvn r1, r1
    ldr r2, [r0, #BOOT_RECORD_CRC_OFFSET]
    cmp r1, r2
    bxne lr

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
