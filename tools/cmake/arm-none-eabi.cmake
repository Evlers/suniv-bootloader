# SPDX-License-Identifier: MIT

# Cross toolchain for the F1C100s/F1C200s bootloader.
#
# This file is selected by the bootloader CMakeLists by default. Pass
# -DCMAKE_TOOLCHAIN_FILE=<file> only to use a different toolchain.
#
# Set CROSS_COMPILE to the GNU Arm toolchain prefix, or ensure
# arm-none-eabi-* is in PATH:
#
#   export CROSS_COMPILE=/path/to/arm-none-eabi/bin/arm-none-eabi-
#   cmake -S . -B build
#
# Without CROSS_COMPILE, the toolchain is expected in PATH as arm-none-eabi-*.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)

if(DEFINED ENV{CROSS_COMPILE} AND NOT "$ENV{CROSS_COMPILE}" STREQUAL "")
  set(_CROSS_COMPILE "$ENV{CROSS_COMPILE}")
else()
  set(_CROSS_COMPILE "arm-none-eabi-")
endif()

get_filename_component(_ARM_GCC_NAME "${_CROSS_COMPILE}gcc" NAME)
get_filename_component(_ARM_GCC_DIR "${_CROSS_COMPILE}gcc" DIRECTORY)
if(_ARM_GCC_DIR STREQUAL "")
  find_program(_ARM_GCC NAMES "${_ARM_GCC_NAME}")
else()
  find_program(_ARM_GCC NAMES "${_ARM_GCC_NAME}"
               PATHS "${_ARM_GCC_DIR}" NO_DEFAULT_PATH)
endif()
if(NOT _ARM_GCC)
  message(FATAL_ERROR "Arm GNU compiler not found for CROSS_COMPILE=${_CROSS_COMPILE}")
endif()
set(CMAKE_C_COMPILER "${_ARM_GCC}" CACHE FILEPATH "" FORCE)
set(CMAKE_ASM_COMPILER "${_ARM_GCC}" CACHE FILEPATH "" FORCE)
unset(_ARM_GCC CACHE)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
