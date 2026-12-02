/*
 * Copyright (c) 2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 *
 * Allwinner suniv BROM boot-image header (eGON.BT0).
 *
 * The BROM reads this fixed 0x60-byte header from the start of the image
 * and enters the image through the branch in the first word. Only the
 * fields below are consumed by the F1C100S/F1C200S boot path; the rest are
 * reserved by the protocol.
 */

#ifndef _SUNIV_BOOT0_HEADER_H_
#define _SUNIV_BOOT0_HEADER_H_

#include <stdint.h>

#define SUNIV_BOOT0_HEADER_SIZE  0x60U
#define SUNIV_BOOT0_ENTRY_OFFSET 0x70U

/* The magic is exactly eight bytes; it is not a NUL-terminated string. */
#define SUNIV_BOOT0_MAGIC_BYTES { 'e', 'G', 'O', 'N', '.', 'B', 'T', '0' }
#define SUNIV_BOOT0_SPL_MARK_BYTES { 'S', 'P', 'L', 0 }

/*
 * ARM branch encoding: target = branch address + 8 + (imm24 << 2).
 * The BROM executes the branch at image offset 0 and must land at 0x70,
 * where the startup padding leads into the exception-vector table.
 */
#define SUNIV_BOOT0_BRANCH_OPCODE 0xEA000000U
#define SUNIV_BOOT0_BRANCH \
    (SUNIV_BOOT0_BRANCH_OPCODE | ((SUNIV_BOOT0_ENTRY_OFFSET - 8U) / 4U))

struct suniv_boot0_header {
    uint32_t branch;         /* 0x00: branch to the BROM entry point */
    uint8_t magic[8];        /* 0x04: "eGON.BT0" */
    uint32_t checksum;       /* 0x0c: filled by mksunxi */
    uint32_t image_size;     /* 0x10: loadable image size in bytes */
    uint8_t spl_mark[4];     /* 0x14: "SPL" for the sunxi SPL variant */
    uint32_t fel_script;     /* 0x18: FEL script address, unused */
    uint32_t fel_script_len; /* 0x1c: FEL script length, unused */
    uint32_t dt_name_offset; /* 0x20: device-tree name offset, unused */
    uint32_t dram_size;      /* 0x24: DRAM size in MiB, unused */
    uint32_t boot_media;     /* 0x28: filled by the BROM */
    uint32_t reserved[13];   /* 0x2c: reserved / string pool */
};

_Static_assert(sizeof(struct suniv_boot0_header) == SUNIV_BOOT0_HEADER_SIZE,
               "suniv boot0 header must be 0x60 bytes");

#endif /* _SUNIV_BOOT0_HEADER_H_ */
