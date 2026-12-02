#!/usr/bin/env python3
# Copyright (c) 2026 Evlers
# SPDX-License-Identifier: MIT

"""Build a suniv application container: 64-byte header + application image.

This is not the BROM eGON header; mksunxi produces that for the bootloader
itself. This tool only packages a raw application image for the container
loader.
"""

import argparse
import os
import struct
import sys
import zlib

MAGIC = 0x474D4953  # "SIMG"
VERSION = 1
HEADER_SIZE = 0x40
FLAG_CRC32 = 1 << 0


def number(value):
    return int(value, 0)


def main():
    parser = argparse.ArgumentParser(
        description="Build a suniv container image (header + raw application image)")
    parser.add_argument("--input", required=True, help="raw application image")
    parser.add_argument("--output", required=True, help="container image")
    parser.add_argument("--load", type=number, default=0x80000000,
                        help="application image load address (default 0x80000000)")
    parser.add_argument("--entry", type=number, default=None,
                        help="entry address (default: same as --load)")
    parser.add_argument("--image-offset", type=number, default=0x1000,
                        help="application image offset (default 0x1000)")
    parser.add_argument("--build-id", type=number, default=0,
                        help="optional build identifier")
    args = parser.parse_args()

    entry = args.load if args.entry is None else args.entry
    if args.image_offset < HEADER_SIZE or args.image_offset & 3:
        parser.error("--image-offset must be >= 0x40 and 4-byte aligned")
    if args.load & 3 or entry & 3:
        parser.error("--load and --entry must be 4-byte aligned")

    with open(args.input, "rb") as source:
        app_image = source.read()
    if not app_image:
        parser.error("application image is empty")

    crc = zlib.crc32(app_image) & 0xFFFFFFFF
    header = struct.pack(
        "<10I24s",
        MAGIC,
        VERSION,
        HEADER_SIZE,
        args.image_offset,
        FLAG_CRC32,
        args.load,
        entry,
        len(app_image),
        crc,
        args.build_id,
        b"\xff" * 24,
    )
    container = header + b"\xff" * (args.image_offset - HEADER_SIZE) + app_image

    output = os.path.abspath(args.output)
    os.makedirs(os.path.dirname(output), exist_ok=True)
    with open(output, "wb") as target:
        target.write(container)

    print("%s: %d bytes, application image %d at +0x%x, load 0x%08x, crc32 0x%08x"
          % (output, len(container), len(app_image), args.image_offset,
             args.load, crc))
    return 0


if __name__ == "__main__":
    sys.exit(main())
