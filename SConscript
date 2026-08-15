import os
import sys
from SCons.Script import Dir, Exit, Import, Return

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
    Import('BOOTLOADER_FLASH_LAYOUT')
except:
    BOOTLOADER_FLASH_LAYOUT = os.path.join(
        BOOTLOADER_ROOT, 'flash_layout.json')

try:
    Import('BOOTLOADER_OUTPUT_ROOT')
except:
    BOOTLOADER_OUTPUT_ROOT = os.path.join(BOOTLOADER_ROOT, 'build')

sys.path.insert(0, os.path.join(BOOTLOADER_ROOT, 'tools'))

from kconfig.scons import load_build_config
from image.scons import add_logo_target
from layout.flash_layout import load_layout
from layout.scons import add_layout_targets

try:
    flash_layout = load_layout(
        BOOTLOADER_FLASH_LAYOUT, image_root=PROJECT_ROOT)
    bootloader_partition = flash_layout['bootloader']
    application_partition = flash_layout['application']
    logo_partition = flash_layout['logo']
except (OSError, TypeError, ValueError) as error:
    print('Invalid flash layout: %s' % error)
    Exit(1)

BOOTLOADER_OUTPUT_ROOT = os.path.abspath(BOOTLOADER_OUTPUT_ROOT)
build_config = load_build_config(
    BOOTLOADER_ROOT, BOOTLOADER_DEFCONFIG,
    logo_partition['size'] if logo_partition else None,
    output_root=BOOTLOADER_OUTPUT_ROOT, image_root=PROJECT_ROOT)
BOOT_CONFIG_HEADER = build_config['header']
BOOT_LINKFLAGS = (
    ' -Wl,--defsym=BOOTLOADER_IMAGE_MAX_SIZE=0x%08X' %
    bootloader_partition['size'])

if build_config['logo'] is not None:
    if logo_partition is None or logo_partition['image_path'] is None:
        print('Invalid flash layout: enabled Boot Logo has no image path')
        Exit(1)
if (build_config['logo'] is None and logo_partition is not None and
        logo_partition['name'] in flash_layout['flash_sets']['default']):
    print('Invalid flash layout: default flash set contains a disabled Boot Logo')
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
BOOTLOADER_BIN = bootloader_partition['image_path']
LINKFLAGS = (DEVICE +
             ' -nostartfiles -Wl,--gc-sections,--print-memory-usage,-Map="' +
             BOOTLOADER_MAP.replace('\\', '/') + '",-cref -T ' +
             cwd + '/linkscripts/link.ld' + BOOT_LINKFLAGS)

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

layout_targets = add_layout_targets(
    env, flash_layout, BOOTLOADER_OUTPUT_ROOT)
FLASH_LAYOUT_HEADER = layout_targets['header']

# Get source file and include path
src  = Glob('./src/*.c')
src += Glob('./src/board/*.c')
src += Glob('./src/image/*.c')
src += Glob('./src/sunxi/*.c')
src += Glob('./src/sunxi/*.S')
src += Glob('./src/arch/*.c')
src += Glob('./src/arch/*.S')
src += Glob('./src/drivers/*.c')
src += Glob('./src/drivers/sfud/src/*.c')
src += Glob('./src/drivers/sfud/port/*.c')
src += Glob('./src/service/*.c')
path  = Glob(cwd + '/include')
path += Glob(cwd + '/include/board')
path += Glob(cwd + '/include/image')
path += Glob(cwd + '/include/arch')
path += Glob(cwd + '/include/sunxi')
path += Glob(cwd + '/include/f1c100s')
path += Glob(cwd + '/include/drivers')
path += Glob(cwd + '/src/drivers/sfud/inc')
path += Glob(cwd + '/include/service')
path += [os.path.dirname(BOOT_CONFIG_HEADER)]
path += [os.path.dirname(str(FLASH_LAYOUT_HEADER))]
CPPDEFINES = ['__ARM32_ARCH__=5']

objects = env.Object(src, CPPPATH=path, CPPDEFINES=CPPDEFINES,
                     CCFLAGS=CCFLAGS +
                     ' -include autoconf.h -include flash_layout.h')
env.Depends(objects, [BOOT_CONFIG_HEADER, FLASH_LAYOUT_HEADER])
program = env.Program('bootloader.elf', objects)
env.Depends(program, layout_targets['partition_table'])

logo_target = add_logo_target(
    env, program, build_config['logo'], BOOTLOADER_ROOT,
    logo_partition['image_path'] if logo_partition else None)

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
    'flash_layout': flash_layout,
    'layout_header': FLASH_LAYOUT_HEADER,
    'partitions_header': layout_targets['partitions_header'],
    'partition_table': layout_targets['partition_table'],
    'application': application_partition,
    'logo_target': logo_target[0] if logo_target else None,
    'logo_enabled': build_config['logo'] is not None,
}

Return('bootloader')
