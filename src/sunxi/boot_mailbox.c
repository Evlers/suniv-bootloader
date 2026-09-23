/*
 * Copyright (c) 2024-2026 Evlers
 *
 * SPDX-License-Identifier: MIT
 */

#include "boot_mailbox.h"

_Static_assert(sizeof(struct suniv_boot_mailbox) == 32U,
               "application boot-mailbox ABI must remain 32 bytes");

volatile struct suniv_boot_mailbox boot_mailbox
    __attribute__((section(".boot_mailbox"), used));
