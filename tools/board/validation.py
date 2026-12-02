# Copyright (c) 2026 Evlers
# SPDX-License-Identifier: MIT

"""Cross-check resolved Bootloader board and feature configuration."""


MIN_SUPPORTED_DRAM_SIZE = 32 * 1024 * 1024
BOOT_RUNTIME_RESERVED_START = 0x81F80000
BOOT_RUNTIME_RESERVED_END = 0x82000000


def validate_build_config(board_config, build_config):
    dram_start = board_config['dram']['base']
    dram_end = dram_start + MIN_SUPPORTED_DRAM_SIZE

    logo = build_config['logo']
    if logo is not None:
        framebuffer_start = logo['framebuffer_address']
        framebuffer_size = logo['framebuffer_size']
        if framebuffer_start & 1:
            raise ValueError('framebuffer address must be two-byte aligned')
        if (framebuffer_size <= 0 or
                framebuffer_start > 0x100000000 - framebuffer_size):
            raise ValueError('framebuffer range exceeds 32-bit address space')
        framebuffer_end = framebuffer_start + framebuffer_size
        if framebuffer_start < dram_start or framebuffer_end > dram_end:
            raise ValueError('framebuffer is outside minimum supported DRAM')
        # The relocated Bootloader starts at 0x81F80000 and its 16 KiB MMU
        # table is placed immediately after the loadable image. Reserve the
        # complete tail of the minimum DRAM window so a future image-size
        # change cannot turn an otherwise valid Logo configuration into a
        # self-overwrite during framebuffer clearing.
        if (framebuffer_start < BOOT_RUNTIME_RESERVED_END and
                BOOT_RUNTIME_RESERVED_START < framebuffer_end):
            raise ValueError('framebuffer overlaps Bootloader runtime reserve')

    if build_config['partition_table']:
        return

    application = build_config['application']
    app_flash_start = application['offset']
    app_flash_end = app_flash_start + application['size']
    app_start = application['load_address']
    app_end = app_start + application['size']
    if app_flash_end > 0x100000000:
        raise ValueError(
            'Application flash range exceeds the 32-bit address space')
    if app_start & 3:
        raise ValueError(
            'Application load address must be four-byte aligned')
    if app_start < dram_start or app_end > dram_end:
        raise ValueError(
            'Application load range is outside minimum supported DRAM')

    if logo is None:
        return

    logo_flash_start = logo['flash_offset']
    logo_flash_end = logo_flash_start + logo['max_size']
    if logo_flash_end > 0x100000000:
        raise ValueError(
            'Boot Logo flash range exceeds the 32-bit address space')
    if (logo_flash_start < app_flash_end and
            app_flash_start < logo_flash_end):
        raise ValueError(
            'Boot Logo flash range overlaps the Application flash range')
    if framebuffer_start < app_end and app_start < framebuffer_end:
        raise ValueError('framebuffer overlaps the Application load range')
