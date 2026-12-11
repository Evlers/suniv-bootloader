#!/bin/sh
#
# Copyright (c) 2026 Evlers
#
# SPDX-License-Identifier: Apache-2.0
#
# Load a DDR debug image over FEL and arm wdt0 immediately before the jump.
# Usage: fel_debug_run.sh <image.bin> [load-address]
#
# The watchdog is armed last: a slow transfer after arming would trip it.
# Suniv WDOG registers:
#   0x01c20cb4 WDOG_CFG   bit 0 = SoC reset
#   0x01c20cb8 WDOG_MODE  bits 7:4 = interval code (7 = 8 s), bit 0 = enable
#   0x01c20cb0 WDOG_CTRL  write 0x14af to reload

set -eu

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then
	echo "usage: $0 <image.bin> [load-address]" >&2
	exit 2
fi

IMAGE=$1
LOAD_ADDR=${2:-0x80000000}

if ! command -v xfel >/dev/null 2>&1; then
	echo "xfel not found in PATH" >&2
	exit 1
fi

if ! xfel version >/dev/null 2>&1; then
	echo "board is not in FEL" >&2
	exit 1
fi

xfel ddr
xfel write "$LOAD_ADDR" "$IMAGE"

xfel write32 0x01c20cb4 1
xfel write32 0x01c20cb8 0
xfel write32 0x01c20cb8 0x71
xfel write32 0x01c20cb0 0x14af

xfel exec "$LOAD_ADDR"
