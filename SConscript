import os

BUILD = 'release'
# BUILD = 'debug'

DEVICE    = ' -mcpu=arm926ej-s -ffunction-sections -fdata-sections'
ASFLAGS   = DEVICE + ' -c -x assembler-with-cpp'
CCFLAGS   = DEVICE + ' -Wall'
CXXFLAGS  = CCFLAGS
if BUILD == 'debug':
    LINKFLAGS = DEVICE + ' -nostartfiles -Wl,--gc-sections,-Map=boot.map,-cref -T ./linkscripts/link.ld'
else:
    LINKFLAGS = DEVICE + ' -nostartfiles -Wl,--gc-sections -T ./linkscripts/link.ld'

if BUILD == 'debug':
    CCFLAGS += ' -O0 -gdwarf-2'
    ASFLAGS += ' -gdwarf-2'
else:
    CCFLAGS += ' -O3'

env = Environment(
    tools = ['mingw'],
    AS = 'arm-none-eabi-gcc', ASFLAGS = ASFLAGS,
    CC = 'arm-none-eabi-gcc', CCFLAGS = CCFLAGS,
    CXX = 'arm-none-eabi-gcc', CXXFLAGS = CXXFLAGS,
    AR = 'arm-none-eabi-ar',  ARFLAGS = '-rc',
    LINK = 'arm-none-eabi-g++', LINKFLAGS = LINKFLAGS
)

env.PrependENVPath('PATH', os.environ['PATH'])

def GetCurrentDir():
    conscript = File('SConscript')
    fn = conscript.rfile()
    name = fn.name
    path = os.path.dirname(fn.abspath)
    return path

cwd  = GetCurrentDir()
src  = Glob(cwd + '/src/*.c')
src += Glob(cwd + '/src/board/*.c')
src += Glob(cwd + '/src/image/*.c')
src += Glob(cwd + '/src/sunxi/*.c')
src += Glob(cwd + '/src/sunxi/*.S')
src += Glob(cwd + '/src/arch/*.c')
src += Glob(cwd + '/src/arch/*.S')
src += Glob(cwd + '/src/drivers/*.c')
src += Glob(cwd + '/src/service/*.c')
path  = Glob(cwd + '/include')
path += Glob(cwd + '/include/board')
path += Glob(cwd + '/include/image')
path += Glob(cwd + '/include/arch')
path += Glob(cwd + '/include/sunxi')
path += Glob(cwd + '/include/f1c100s')
path += Glob(cwd + '/include/service')
CPPDEFINES = ['__ARM32_ARCH__=5']

env.Program('spl.elf', src, CPPPATH=path, CPPDEFINES = CPPDEFINES)

if BUILD == 'debug':
    env.AddPostAction('spl.elf', 'arm-none-eabi-objdump -D -S $TARGET > boot.asm\n')
env.AddPostAction('spl.elf', 'arm-none-eabi-objcopy -O binary $TARGET boot.bin\n')
env.AddPostAction('spl.elf', 'arm-none-eabi-size $TARGET\n')
env.AddPostAction('spl.elf', 'tools\\sunxi\\mksunxi.exe boot.bin')

env.Clean('spl.elf', '../boot.bin')
env.Clean('spl.elf', '../boot.asm')
env.Clean('spl.elf', '../boot.map')
env.Clean('spl.elf', '../.sconsign.dblite')
