#!/usr/bin/env python3
"""Convert an image to the RGB565 BMP format used by the Bootloader."""

from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path
from typing import Tuple

try:
    from PIL import Image, ImageOps
except ImportError as exc:
    requirements = Path(__file__).resolve().with_name("requirements.txt")
    raise SystemExit(
        "Pillow is required by the Python running SCons. Install it with:\n"
        f'"{sys.executable}" -m pip install -r "{requirements}"'
    ) from exc


BMP_HEADER_SIZE = 66
BMP_COMPRESSION_BITFIELDS = 3
RGB565_RED_MASK = 0xF800
RGB565_GREEN_MASK = 0x07E0
RGB565_BLUE_MASK = 0x001F

DEFAULT_SIZE = (320, 180)
DEFAULT_BACKGROUND = (0, 0, 0)
DEFAULT_MAX_SIZE = 1_007_616


def parse_size(value: str) -> Tuple[int, int]:
    """Parse WIDTHxHEIGHT and reject zero or negative dimensions."""
    try:
        width_text, height_text = value.lower().split("x", maxsplit=1)
        width = int(width_text, 10)
        height = int(height_text, 10)
    except (TypeError, ValueError) as exc:
        raise argparse.ArgumentTypeError("size must be WIDTHxHEIGHT") from exc

    if width <= 0 or height <= 0:
        raise argparse.ArgumentTypeError("width and height must be positive")
    return width, height


def parse_color(value: str) -> Tuple[int, int, int]:
    """Parse a background color written as #RRGGBB or RRGGBB."""
    color = value[1:] if value.startswith("#") else value
    if len(color) != 6:
        raise argparse.ArgumentTypeError("background must be #RRGGBB")
    try:
        return tuple(int(color[index : index + 2], 16) for index in (0, 2, 4))
    except ValueError as exc:
        raise argparse.ArgumentTypeError("background must be #RRGGBB") from exc


def prepare_image(
    source: Image.Image,
    size: Tuple[int, int],
    fit: str,
    background: Tuple[int, int, int],
) -> Image.Image:
    """Resize and alpha-composite the source onto an opaque RGB canvas."""
    rgba = source.convert("RGBA")

    if fit == "cover":
        canvas = ImageOps.fit(rgba, size, method=Image.Resampling.LANCZOS)
    elif fit == "stretch":
        canvas = rgba.resize(size, resample=Image.Resampling.LANCZOS)
    else:
        resized = ImageOps.contain(rgba, size, method=Image.Resampling.LANCZOS)
        canvas = Image.new("RGBA", size, (*background, 255))
        position = (
            (size[0] - resized.width) // 2,
            (size[1] - resized.height) // 2,
        )
        canvas.alpha_composite(resized, position)

    opaque_background = Image.new("RGBA", size, (*background, 255))
    opaque_background.alpha_composite(canvas)
    return opaque_background.convert("RGB")


def rgb888_to_rgb565(red: int, green: int, blue: int) -> int:
    """Quantize 8-bit RGB channels to an RGB565 pixel."""
    red5 = (red * 31 + 127) // 255
    green6 = (green * 63 + 127) // 255
    blue5 = (blue * 31 + 127) // 255
    return (red5 << 11) | (green6 << 5) | blue5


def write_rgb565_bmp(image: Image.Image, output_path: Path) -> int:
    """Write a bottom-up BITMAPINFOHEADER BMP with explicit RGB565 masks."""
    width, height = image.size
    row_stride = (width * 2 + 3) & ~3
    row_padding = bytes(row_stride - width * 2)
    pixel_data_size = row_stride * height
    file_size = BMP_HEADER_SIZE + pixel_data_size

    file_header = struct.pack(
        "<2sIHHI", b"BM", file_size, 0, 0, BMP_HEADER_SIZE
    )
    dib_header = struct.pack(
        "<IiiHHIIiiII",
        40,
        width,
        height,
        1,
        16,
        BMP_COMPRESSION_BITFIELDS,
        pixel_data_size,
        0,
        0,
        0,
        0,
    )
    color_masks = struct.pack(
        "<III", RGB565_RED_MASK, RGB565_GREEN_MASK, RGB565_BLUE_MASK
    )

    output_path.parent.mkdir(parents=True, exist_ok=True)
    pixels = image.load()
    with output_path.open("wb") as output:
        output.write(file_header)
        output.write(dib_header)
        output.write(color_masks)

        for y in range(height - 1, -1, -1):
            row = bytearray(width * 2)
            for x in range(width):
                pixel = rgb888_to_rgb565(*pixels[x, y])
                struct.pack_into("<H", row, x * 2, pixel)
            output.write(row)
            output.write(row_padding)

    return file_size


def build_argument_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description=(
            "Convert a Pillow-supported image to a 16-bit RGB565 BMP with "
            "BI_BITFIELDS masks. The compact default avoids reading a "
            "full-screen image during boot."
        )
    )
    parser.add_argument("input", type=Path, help="source PNG, JPEG, BMP, etc.")
    parser.add_argument(
        "output",
        type=Path,
        nargs="?",
        help="output BMP (default: <input stem>.rgb565.bmp)",
    )
    parser.add_argument(
        "--size",
        type=parse_size,
        default=DEFAULT_SIZE,
        metavar="WIDTHxHEIGHT",
        help="output dimensions (default: 320x180)",
    )
    parser.add_argument(
        "--fit",
        choices=("contain", "cover", "stretch"),
        default="contain",
        help="resize policy (default: contain)",
    )
    parser.add_argument(
        "--background",
        type=parse_color,
        default=DEFAULT_BACKGROUND,
        metavar="#RRGGBB",
        help="background used for padding/transparency (default: #000000)",
    )
    parser.add_argument(
        "--max-size",
        type=int,
        default=DEFAULT_MAX_SIZE,
        metavar="BYTES",
        help="reject output larger than this many bytes; 0 disables the check",
    )
    return parser


def main() -> int:
    args = build_argument_parser().parse_args()
    output_path = args.output or args.input.with_name(
        f"{args.input.stem}.rgb565.bmp"
    )

    if not args.input.is_file():
        print(f"error: input file does not exist: {args.input}", file=sys.stderr)
        return 2
    if args.max_size < 0:
        print("error: --max-size cannot be negative", file=sys.stderr)
        return 2

    with Image.open(args.input) as source:
        image = prepare_image(source, args.size, args.fit, args.background)

    width, height = image.size
    row_stride = (width * 2 + 3) & ~3
    predicted_size = BMP_HEADER_SIZE + row_stride * height
    if args.max_size and predicted_size > args.max_size:
        print(
            f"error: output would be {predicted_size} bytes, exceeding "
            f"--max-size {args.max_size}",
            file=sys.stderr,
        )
        return 2

    written_size = write_rgb565_bmp(image, output_path)
    print(
        f"Wrote {output_path} ({width}x{height}, RGB565 BITFIELDS, "
        f"{written_size} bytes)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
