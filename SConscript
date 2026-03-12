import os
from SCons.Script import Import

try:
    Import('BOOT_CPPDEFINES')
except:
    BOOT_CPPDEFINES = 'USE_UART0'

def _split_items(raw):
    return [item for item in raw.replace(',', ' ').split() if item]

BUILD = 'release'
# BUILD = 'debug'

# Get current directory
conscript = File('SConscript')
fn = conscript.rfile()
name = fn.name
cwd = os.path.dirname(fn.abspath)

DEVICE    = ' -mcpu=arm926ej-s -ffunction-sections -fdata-sections'
ASFLAGS   = DEVICE + ' -c -x assembler-with-cpp'
CCFLAGS   = DEVICE + ' -Wall'
CXXFLAGS  = CCFLAGS
LINKFLAGS = DEVICE + ' -nostartfiles -Wl,--gc-sections,--print-memory-usage,-Map=boot.map,-cref -T ' + cwd + '/linkscripts/link.ld'

if BUILD == 'debug':
    CCFLAGS += ' -O0 -gdwarf-2'
    ASFLAGS += ' -gdwarf-2'
else:
    CCFLAGS += ' -O3'

# Use the cross-compiler in the RT-Thread env tool
env = Environment(
    tools = ['mingw'],
    ARCH = 'arm',
    AS = 'arm-none-eabi-gcc', ASFLAGS = ASFLAGS,
    CC = 'arm-none-eabi-gcc', CCFLAGS = CCFLAGS,
    CXX = 'arm-none-eabi-gcc', CXXFLAGS = CXXFLAGS,
    AR = 'arm-none-eabi-ar',  ARFLAGS = '-rc',
    LINK = 'arm-none-eabi-g++', LINKFLAGS = LINKFLAGS,
    ARCOMSTR = 'AR $TARGET',
    ASCOMSTR = 'AS $TARGET',
    ASPPCOMSTR = 'AS $TARGET',
    CCCOMSTR = 'CC $TARGET',
    CXXCOMSTR = 'CXX $TARGET',
    LINKCOMSTR = 'LINK $TARGET'
)

env.PrependENVPath('PATH', os.environ['PATH'])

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
extra_boot_defines = _split_items(BOOT_CPPDEFINES)
CPPDEFINES = ['__ARM32_ARCH__=5'] + extra_boot_defines


env.Program('boot.elf', src, CPPPATH=path, CPPDEFINES = CPPDEFINES)

env.AddPostAction('boot.elf', 'arm-none-eabi-objdump -D -S $TARGET > boot.asm\n')
env.AddPostAction('boot.elf', 'arm-none-eabi-objcopy -O binary $TARGET boot.bin\n')
env.AddPostAction('boot.elf', 'arm-none-eabi-size --format=gnu $TARGET\n')
if os.name == 'posix':
    env.AddPostAction('boot.elf', 'tools/sunxi/mksunxi boot.bin')
elif os.name == 'nt':
    env.AddPostAction('boot.elf', 'tools\\sunxi\\mksunxi.exe boot.bin')

env.Clean('boot.elf', '../build')
env.Clean('boot.elf', '../boot.bin')
env.Clean('boot.elf', '../boot.asm')
env.Clean('boot.elf', '../boot.map')
env.Clean('boot.elf', '../.sconsign.dblite')
