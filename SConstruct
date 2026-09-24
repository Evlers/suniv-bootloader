import os

from SCons.Script import Dir, SConscript


BOOTLOADER_ROOT = Dir('#').abspath
BOOTLOADER_OUTPUT_ROOT = os.path.join(BOOTLOADER_ROOT, 'build')
SConscript('SConscript', variant_dir='build', duplicate=False,
           exports={
               'BOOTLOADER_ROOT': BOOTLOADER_ROOT,
               'BOOTLOADER_OUTPUT_ROOT': BOOTLOADER_OUTPUT_ROOT,
           })
