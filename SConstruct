# SPDX-License-Identifier: MIT

import os

from SCons.Script import Dir, GetLaunchDir, SConscript


BOOTLOADER_ROOT = Dir('#').abspath
BOOTLOADER_OUTPUT_ROOT = os.path.join(BOOTLOADER_ROOT, 'build')
exports = {
    'BOOTLOADER_ROOT': BOOTLOADER_ROOT,
    'BOOTLOADER_OUTPUT_ROOT': BOOTLOADER_OUTPUT_ROOT,
}
bootloader_defconfig = os.environ.get('BOOTLOADER_DEFCONFIG')
if bootloader_defconfig:
    if not os.path.isabs(bootloader_defconfig):
        launch_candidate = os.path.join(
            GetLaunchDir(), bootloader_defconfig)
        if os.path.isfile(launch_candidate):
            bootloader_defconfig = launch_candidate
        else:
            bootloader_defconfig = os.path.join(
                BOOTLOADER_ROOT, bootloader_defconfig)
        bootloader_defconfig = os.path.abspath(bootloader_defconfig)
    exports['BOOTLOADER_DEFCONFIG'] = bootloader_defconfig
SConscript('SConscript', variant_dir='build', duplicate=False, exports=exports)
