# SPDX-License-Identifier: MIT

import os
import sys
from SCons.Script import Dir, Exit, GetLaunchDir, Import, Return

conscript = File('SConscript')
fn = conscript.rfile()
name = fn.name
cwd = os.path.dirname(fn.abspath)
PROJECT_ROOT = Dir('#').abspath

try:
    Import('BOOTLOADER_ROOT')
except:
    BOOTLOADER_ROOT = cwd

try:
    Import('BOOTLOADER_DEFCONFIG')
except:
    BOOTLOADER_DEFCONFIG = None

try:
    Import('BOOTLOADER_OUTPUT_ROOT')
except:
    BOOTLOADER_OUTPUT_ROOT = os.path.join(BOOTLOADER_ROOT, 'build')

sys.path.insert(0, os.path.join(BOOTLOADER_ROOT, 'tools'))

from kconfig.scons import load_build_config
from board.board_config import load_board_config
from board.scons import add_board_target
from board.validation import validate_build_config

BOOTLOADER_OUTPUT_ROOT = os.path.abspath(BOOTLOADER_OUTPUT_ROOT)
build_config = load_build_config(
    BOOTLOADER_ROOT, BOOTLOADER_DEFCONFIG,
    output_root=BOOTLOADER_OUTPUT_ROOT, image_root=PROJECT_ROOT,
    launch_root=GetLaunchDir())
BOOT_CONFIG_HEADER = build_config['header']
try:
    # The selected defconfig owns the board-profile path. Parsing, schema
    # validation, and header generation remain entirely inside Bootloader.
    board_config = load_board_config(build_config['board_config_path'])
except (OSError, TypeError, ValueError) as error:
    print('Invalid Bootloader board configuration: %s' % error)
    Exit(1)
try:
    validate_build_config(board_config, build_config)
except (KeyError, TypeError, ValueError) as error:
    print('Invalid Bootloader configuration: %s' % error)
    Exit(1)

BUILD = 'release'
# BUILD = 'debug'
CROSS_COMPILE = os.environ.get('CROSS_COMPILE', 'arm-none-eabi-')

DEVICE    = ' -mcpu=arm926ej-s -ffunction-sections -fdata-sections'
ASFLAGS   = DEVICE + ' -c -x assembler-with-cpp'
CCFLAGS   = DEVICE + ' -Wall'
CXXFLAGS  = CCFLAGS
BOOTLOADER_MAP = os.path.join(BOOTLOADER_OUTPUT_ROOT, 'bootloader.map')
BOOTLOADER_ASM = os.path.join(BOOTLOADER_OUTPUT_ROOT, 'bootloader.asm')
BOOTLOADER_BIN = os.path.join(BOOTLOADER_OUTPUT_ROOT, 'bootloader.bin')
LINKFLAGS = (DEVICE +
             ' -nostartfiles -Wl,--gc-sections,--print-memory-usage,-Map="' +
             BOOTLOADER_MAP.replace('\\', '/') + '",-cref -T ' +
             cwd + '/linkscripts/link.ld')

if BUILD == 'debug':
    CCFLAGS += ' -O0 -gdwarf-2'
    ASFLAGS += ' -gdwarf-2'
else:
    CCFLAGS += ' -O3'

# Use the cross-compiler in the RT-Thread env tool
env = Environment(
    tools = ['mingw'],
    ARCH = 'arm',
    AS = CROSS_COMPILE + 'gcc', ASFLAGS = ASFLAGS,
    CC = CROSS_COMPILE + 'gcc', CCFLAGS = CCFLAGS,
    CXX = CROSS_COMPILE + 'gcc', CXXFLAGS = CXXFLAGS,
    AR = CROSS_COMPILE + 'ar',  ARFLAGS = '-rc',
    LINK = CROSS_COMPILE + 'g++', LINKFLAGS = LINKFLAGS,
    OBJDUMP = CROSS_COMPILE + 'objdump',
    OBJCOPY = CROSS_COMPILE + 'objcopy',
    SIZE = CROSS_COMPILE + 'size',
    ARCOMSTR = 'AR $TARGET',
    ASCOMSTR = 'AS $TARGET',
    ASPPCOMSTR = 'AS $TARGET',
    CCCOMSTR = 'CC $TARGET',
    CXXCOMSTR = 'CXX $TARGET',
    LINKCOMSTR = 'LINK $TARGET'
)

if os.environ.get('RTT_EXEC_PATH'):
    env.PrependENVPath('PATH', os.environ['RTT_EXEC_PATH'])

BOARD_CONFIG_HEADER = add_board_target(
    env, board_config, BOOTLOADER_OUTPUT_ROOT)

# Get source file and include path
src  = Glob('./src/*.c')
src += Glob('./src/board/*.c')
src += Glob('./src/image/*.c')
src += Glob('./src/sunxi/*.c')
src += Glob('./src/sunxi/*.S')
src += Glob('./src/arch/*.c')
src += Glob('./src/arch/*.S')
src += Glob('./src/hal/*.c')
src += Glob('./src/drivers/sfud/src/*.c')
src += Glob('./src/drivers/sfud/port/*.c')
src += Glob('./src/service/*.c')
path  = Glob(cwd + '/include')
path += Glob(cwd + '/include/board')
path += Glob(cwd + '/include/image')
path += Glob(cwd + '/include/arch')
path += Glob(cwd + '/include/sunxi')
path += Glob(cwd + '/include/f1c100s')
path += Glob(cwd + '/include/hal')
path += Glob(cwd + '/src/drivers/sfud/inc')
path += Glob(cwd + '/include/service')
path += [os.path.dirname(BOOT_CONFIG_HEADER)]
path += [os.path.dirname(str(BOARD_CONFIG_HEADER))]
CPPDEFINES = ['__ARM32_ARCH__=5']

objects = env.Object(src, CPPPATH=path, CPPDEFINES=CPPDEFINES,
                     CCFLAGS=CCFLAGS +
                     ' -include autoconf.h -include board_config.h')
env.Depends(objects, [BOOT_CONFIG_HEADER, BOARD_CONFIG_HEADER])
program = env.Program('bootloader.elf', objects)

env.AddPostAction('bootloader.elf',
                  '$OBJDUMP -D -S $TARGET > "' + BOOTLOADER_ASM + '"\n')
env.AddPostAction('bootloader.elf',
                  '$OBJCOPY -O binary $TARGET "' + BOOTLOADER_BIN + '"\n')
env.AddPostAction('bootloader.elf', '$SIZE --format=gnu $TARGET\n')
if os.name == 'posix':
    env.AddPostAction('bootloader.elf',
                      'tools/sunxi/mksunxi "' + BOOTLOADER_BIN + '"')
elif os.name == 'nt':
    env.AddPostAction('bootloader.elf',
                      'tools\\sunxi\\mksunxi.exe "' + BOOTLOADER_BIN + '"')

env.Clean('bootloader.elf', [BOOTLOADER_MAP, BOOTLOADER_ASM, BOOTLOADER_BIN])
env.Clean('bootloader.elf', '__pycache__')
env.Clean('bootloader.elf', '../.sconsign.dblite')

bootloader = {
    'program': program,
    'board': board_config,
    'config': build_config,
    'board_header': BOARD_CONFIG_HEADER,
    'logo_enabled': build_config['logo'] is not None,
    'output_image': BOOTLOADER_BIN,
}

Return('bootloader')
