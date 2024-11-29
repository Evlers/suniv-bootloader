/*
 * Copyright (c) 2006-2024 Evlers
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-15     Evlers       first implementation
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "sunxi_image.h"

#define BROM_FILE_HEAD_SIZE_OFFSET (((sizeof(struct boot_file_head) + sizeof(int)) / sizeof(int) + 1))
#define JUMP_INSTRUCTION (BROM_FILE_HEAD_SIZE_OFFSET | 0xEA000000)

extern uint32_t __spl_size[];
extern uint32_t __image_start[];

const __attribute__((section(".boot0_head"))) struct boot_file_head boot_head = {
        .b_instruction = JUMP_INSTRUCTION,
        .magic = BOOT0_MAGIC,
        .check_sum = 0,
        .length = (uint32_t)__spl_size,
        .spl_signature = SPL_SIGNATURE,
        .fel_script_address = 0,
        .fel_uEnv_length = 0,
        .dt_name_offset = 0,
        .dram_size = 0,
        .boot_media = 0,
        .string_pool = { 0 },
};
