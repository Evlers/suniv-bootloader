import os

from SCons.Script import Dir, SConscript


BOOTLOADER_ROOT = Dir('#').abspath
BOOTLOADER_FLASH_LAYOUT = os.path.join(BOOTLOADER_ROOT, 'flash_layout.json')
BOOTLOADER_OUTPUT_ROOT = os.path.join(BOOTLOADER_ROOT, 'build')
SConscript('SConscript', variant_dir='build', duplicate=False,
           exports={
               'BOOTLOADER_ROOT': BOOTLOADER_ROOT,
               'BOOTLOADER_FLASH_LAYOUT': BOOTLOADER_FLASH_LAYOUT,
               'BOOTLOADER_OUTPUT_ROOT': BOOTLOADER_OUTPUT_ROOT,
           })
