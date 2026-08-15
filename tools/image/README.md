# RGB565 BMP converter

`convert_to_rgb565_bmp.py` converts PNG, JPEG, BMP, and other Pillow-supported
images to the exact BMP variant expected by the Bootloader display driver:

- 16 bits per pixel, RGB565
- `BI_BITFIELDS` compression with `0xF800`, `0x07E0`, `0x001F` masks
- 40-byte `BITMAPINFOHEADER` and a 66-byte pixel-data offset
- bottom-up rows with four-byte row alignment

Install the single dependency from the Bootloader directory after activating
the same Python environment that runs SCons:

```powershell
. "$HOME/.env/env.ps1"
python -m pip install -r tools/image/requirements.txt
```

Using a different Python may leave the SCons interpreter without Pillow.

When `CONFIG_BOOT_USING_LOGO=y`, the Bootloader SCons integration reads
`CONFIG_BOOT_LOGO_IMAGE_PATH`, `CONFIG_BOOT_LOGO_IMAGE_WIDTH`, and
`CONFIG_BOOT_LOGO_IMAGE_HEIGHT`. `tools/image/scons.py` then creates the BMP
target and invokes this converter automatically.
Relative source paths are resolved from the top-level SCons project directory;
for standalone builds this is the Bootloader directory. The result is written
to the Logo partition's final `image` path from `flash_layout.json`
(standalone default: `build/bootlogo.bmp`) and is rejected if it exceeds the
Logo partition or the configured LCD dimensions.

Manually convert the supplied generic Allwinner source when needed:

```shell
python tools/image/convert_to_rgb565_bmp.py assets/logo/allwinner_boot_logo.png build/bootlogo.bmp
```

Generated BMP files belong in `build/` and are not kept with source assets.

The compact default is `320x180`, using `contain`, background color `#000000`,
and a maximum file size determined by the selected flash layout. The
Bootloader clears the full
framebuffer and places this smaller BMP according to the horizontal and
vertical alignment selected in Kconfig; both default to `Center`. Run the
script with `--help` to change the resize policy, dimensions, background, or
size limit.

Keep the generated BMP no larger than the configured LCD. Prefer a tight,
small canvas because startup time is proportional to the pixel data read from
SPI NOR; the Bootloader does not scale images at runtime.
