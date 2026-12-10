# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.16)

# Use the bundled ARM toolchain by default. Pass -DCMAKE_TOOLCHAIN_FILE=...
# only when a different toolchain is needed.
if(NOT CMAKE_TOOLCHAIN_FILE AND NOT DEFINED CMAKE_C_COMPILER)
  set(CMAKE_TOOLCHAIN_FILE
      "${CMAKE_CURRENT_SOURCE_DIR}/tools/cmake/arm-none-eabi.cmake"
      CACHE FILEPATH "Toolchain file")
endif()

# CMake build for the Bootloader. SCons remains supported and shares the same
# Kconfig, defconfig, and board profile.
project(suniv_bootloader LANGUAGES C ASM)

if(NOT CMAKE_CROSSCOMPILING)
  message(FATAL_ERROR
    "Use the ARM cross toolchain, or pass a toolchain with "
    "-DCMAKE_TOOLCHAIN_FILE=<file>.")
endif()

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

find_package(Python3 COMPONENTS Interpreter QUIET)

# The default Python may not have kconfiglib. Prefer the interpreter found by
# CMake, but fall back to another system interpreter that can import it before
# giving up.
set(BOOTLOADER_PYTHON "" CACHE FILEPATH
    "Python interpreter with kconfiglib")
if(NOT BOOTLOADER_PYTHON)
  set(_python_candidates "${Python3_EXECUTABLE}")
  find_program(_python3_path NAMES python3)
  list(APPEND _python_candidates "${_python3_path}")
  if(CMAKE_HOST_UNIX)
    list(APPEND _python_candidates /usr/bin/python3 /usr/local/bin/python3)
  endif()
  list(REMOVE_DUPLICATES _python_candidates)
  foreach(_candidate IN LISTS _python_candidates)
    if(_candidate AND EXISTS "${_candidate}")
      execute_process(
        COMMAND "${_candidate}" -c "import kconfiglib"
        RESULT_VARIABLE _kconfiglib_result
        OUTPUT_QUIET ERROR_QUIET)
      if(_kconfiglib_result EQUAL 0)
        set(BOOTLOADER_PYTHON "${_candidate}")
        break()
      endif()
    endif()
  endforeach()
endif()
if(NOT BOOTLOADER_PYTHON)
  message(FATAL_ERROR
    "No Python interpreter with kconfiglib was found.\n"
    "Install it with: python -m pip install -r tools/kconfig/requirements.txt\n"
    "or select one with -DBOOTLOADER_PYTHON=<path-to-python>")
endif()
message(STATUS "Bootloader Python: ${BOOTLOADER_PYTHON}")

set(BOOTLOADER_LAUNCH_DIR "" CACHE PATH
    "Base directory for workspace-relative profile paths")
if(BOOTLOADER_LAUNCH_DIR STREQUAL "")
  set(BOOTLOADER_LAUNCH_DIR "$ENV{PWD}")
endif()
set(BOOTLOADER_DEFCONFIG "${CMAKE_CURRENT_SOURCE_DIR}/defconfig"
    CACHE STRING "Kconfig defconfig seed")
set(BOOTLOADER_BOARD_CONFIG ""
    CACHE FILEPATH "Board JSON; empty uses BOOT_BOARD_CONFIG_PATH")
set(BOOTLOADER_GENERATED_DIR "${CMAKE_BINARY_DIR}/generated"
    CACHE PATH "Directory for generated headers")
set(BOOTLOADER_CONFIG "${BOOTLOADER_GENERATED_DIR}/.config"
    CACHE FILEPATH "Kconfig .config path")
set(BOOTLOADER_CONFIG_COMMAND "olddefconfig"
    CACHE STRING "Kconfig command run at configure time")
set_property(CACHE BOOTLOADER_CONFIG_COMMAND
    PROPERTY STRINGS defconfig olddefconfig)
if(NOT BOOTLOADER_CONFIG_COMMAND MATCHES "^(defconfig|olddefconfig)$")
  message(FATAL_ERROR
    "BOOTLOADER_CONFIG_COMMAND must be defconfig or olddefconfig.\n"
    "Use the menuconfig or savedefconfig target for the other commands.")
endif()

if(BOOTLOADER_DEFCONFIG AND NOT IS_ABSOLUTE "${BOOTLOADER_DEFCONFIG}")
  # Prefer the directory where CMake was invoked, then the source directory.
  set(_bootloader_defconfig
      "${CMAKE_CURRENT_SOURCE_DIR}/${BOOTLOADER_DEFCONFIG}")
  if(NOT "${BOOTLOADER_LAUNCH_DIR}" STREQUAL "")
    if(EXISTS "${BOOTLOADER_LAUNCH_DIR}/${BOOTLOADER_DEFCONFIG}")
      set(_bootloader_defconfig
          "${BOOTLOADER_LAUNCH_DIR}/${BOOTLOADER_DEFCONFIG}")
    endif()
  endif()
  get_filename_component(BOOTLOADER_DEFCONFIG
      "${_bootloader_defconfig}" ABSOLUTE)
  unset(_bootloader_defconfig)
endif()
if(BOOTLOADER_BOARD_CONFIG AND NOT IS_ABSOLUTE "${BOOTLOADER_BOARD_CONFIG}")
  set(BOOTLOADER_BOARD_CONFIG
      "${CMAKE_CURRENT_SOURCE_DIR}/${BOOTLOADER_BOARD_CONFIG}"
      CACHE FILEPATH "" FORCE)
endif()

set(_configure_args
  --root "${CMAKE_CURRENT_SOURCE_DIR}"
  --defconfig "${BOOTLOADER_DEFCONFIG}"
  --config "${BOOTLOADER_CONFIG}"
  --generated-dir "${BOOTLOADER_GENERATED_DIR}")
if(NOT "${BOOTLOADER_LAUNCH_DIR}" STREQUAL "")
  list(APPEND _configure_args --launch-dir "${BOOTLOADER_LAUNCH_DIR}")
endif()
if(BOOTLOADER_BOARD_CONFIG)
  list(APPEND _configure_args --board-config "${BOOTLOADER_BOARD_CONFIG}")
endif()

execute_process(
  COMMAND "${BOOTLOADER_PYTHON}"
          "${CMAKE_CURRENT_SOURCE_DIR}/tools/kconfig/cmake.py"
          "${BOOTLOADER_CONFIG_COMMAND}"
          ${_configure_args}
  RESULT_VARIABLE _configure_result
  OUTPUT_VARIABLE _configure_output
  ERROR_VARIABLE _configure_error)
if(NOT _configure_result EQUAL 0)
  message(FATAL_ERROR
    "Bootloader configuration failed:\n${_configure_output}${_configure_error}")
endif()
message(STATUS "${_configure_output}")

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  "${BOOTLOADER_DEFCONFIG}"
  "${CMAKE_CURRENT_SOURCE_DIR}/Kconfig"
  "${CMAKE_CURRENT_SOURCE_DIR}/board.json"
  "${CMAKE_CURRENT_SOURCE_DIR}/tools/kconfig/kconfig.py"
  "${CMAKE_CURRENT_SOURCE_DIR}/tools/kconfig/cmake.py"
  "${CMAKE_CURRENT_SOURCE_DIR}/tools/board/board_config.py"
  "${CMAKE_CURRENT_SOURCE_DIR}/tools/board/validation.py")
# A profile keeps board.json next to its defconfig. Track that file too so a
# board change under an external profile triggers a CMake reconfigure.
get_filename_component(_profile_dir "${BOOTLOADER_DEFCONFIG}" DIRECTORY)
if(EXISTS "${_profile_dir}/board.json")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${_profile_dir}/board.json")
endif()
if(BOOTLOADER_BOARD_CONFIG)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${BOOTLOADER_BOARD_CONFIG}")
endif()

file(GLOB BOOTLOADER_C_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/board/*.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/image/*.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/sunxi/*.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/arch/*.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/hal/*.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/drivers/sfud/src/*.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/drivers/sfud/port/*.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/service/*.c")

file(GLOB BOOTLOADER_ASM_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/sunxi/*.S"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/arch/*.S")

add_executable(suniv_bootloader
  ${BOOTLOADER_C_SOURCES}
  ${BOOTLOADER_ASM_SOURCES})

target_include_directories(suniv_bootloader PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/board"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/image"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/arch"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/sunxi"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/f1c100s"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/hal"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/service"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/drivers/sfud/inc"
  "${BOOTLOADER_GENERATED_DIR}")

target_compile_definitions(suniv_bootloader PRIVATE __ARM32_ARCH__=5)

target_compile_options(suniv_bootloader PRIVATE
  $<$<COMPILE_LANGUAGE:C>:-mcpu=arm926ej-s>
  $<$<COMPILE_LANGUAGE:C>:-ffunction-sections>
  $<$<COMPILE_LANGUAGE:C>:-fdata-sections>
  $<$<COMPILE_LANGUAGE:C>:-Wall>
  $<$<AND:$<COMPILE_LANGUAGE:C>,$<CONFIG:Debug>>:-O0>
  $<$<AND:$<COMPILE_LANGUAGE:C>,$<CONFIG:Debug>>:-gdwarf-2>
  $<$<AND:$<COMPILE_LANGUAGE:C>,$<CONFIG:Release>>:-O3>
  $<$<COMPILE_LANGUAGE:ASM>:-mcpu=arm926ej-s>
  $<$<COMPILE_LANGUAGE:ASM>:-x>
  $<$<COMPILE_LANGUAGE:ASM>:assembler-with-cpp>
  "SHELL:-include \"${BOOTLOADER_GENERATED_DIR}/autoconf.h\""
  "SHELL:-include \"${BOOTLOADER_GENERATED_DIR}/board_config.h\"")

set(BOOTLOADER_MAP "${CMAKE_BINARY_DIR}/bootloader.map")
set(BOOTLOADER_ASM "${CMAKE_BINARY_DIR}/bootloader.asm")
set(BOOTLOADER_BIN "${CMAKE_BINARY_DIR}/bootloader.bin")
set(BOOTLOADER_LINKER_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/linkscripts/link.ld")

target_link_options(suniv_bootloader PRIVATE
  -mcpu=arm926ej-s
  -nostartfiles
  "-Wl,--gc-sections"
  "-Wl,--print-memory-usage"
  "-Wl,-Map,${BOOTLOADER_MAP}"
  "-Wl,-cref"
  "-T${BOOTLOADER_LINKER_SCRIPT}")

set_target_properties(suniv_bootloader PROPERTIES
  OUTPUT_NAME bootloader
  PREFIX ""
  SUFFIX ".elf"
  LINK_DEPENDS "${BOOTLOADER_LINKER_SCRIPT}")

add_custom_target(menuconfig
  COMMAND "${BOOTLOADER_PYTHON}"
          "${CMAKE_CURRENT_SOURCE_DIR}/tools/kconfig/cmake.py" menuconfig
          ${_configure_args}
  COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_CURRENT_SOURCE_DIR}"
          -B "${CMAKE_BINARY_DIR}"
  COMMENT "Configuring the bootloader with menuconfig"
  VERBATIM)
set_property(TARGET menuconfig PROPERTY USES_TERMINAL true)

add_custom_target(savedefconfig
  COMMAND "${BOOTLOADER_PYTHON}"
          "${CMAKE_CURRENT_SOURCE_DIR}/tools/kconfig/cmake.py" savedefconfig
          ${_configure_args}
  COMMENT "Saving the bootloader defconfig"
  VERBATIM)
set_property(TARGET savedefconfig PROPERTY USES_TERMINAL true)

if(NOT CMAKE_OBJCOPY)
  message(FATAL_ERROR "arm-none-eabi-objcopy was not found")
endif()
if(NOT CMAKE_OBJDUMP)
  message(FATAL_ERROR "arm-none-eabi-objdump was not found")
endif()

if(CMAKE_HOST_WIN32)
  set(BOOTLOADER_MKSUNXI
      "${CMAKE_CURRENT_SOURCE_DIR}/tools/sunxi/mksunxi.exe")
else()
  set(BOOTLOADER_MKSUNXI
      "${CMAKE_CURRENT_SOURCE_DIR}/tools/sunxi/mksunxi")
endif()
if(NOT EXISTS "${BOOTLOADER_MKSUNXI}")
  message(FATAL_ERROR "mksunxi not found: ${BOOTLOADER_MKSUNXI}")
endif()

add_custom_command(TARGET suniv_bootloader POST_BUILD
  COMMAND "${CMAKE_COMMAND}"
          "-DOBJDUMP=${CMAKE_OBJDUMP}"
          "-DTARGET=$<TARGET_FILE:suniv_bootloader>"
          "-DOUTPUT=${BOOTLOADER_ASM}"
          -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/cmake/objdump.cmake"
  COMMENT "Generating bootloader.asm"
  VERBATIM)

add_custom_command(TARGET suniv_bootloader POST_BUILD
  COMMAND "${CMAKE_OBJCOPY}" -O binary
          "$<TARGET_FILE:suniv_bootloader>" "${BOOTLOADER_BIN}"
  COMMAND "${BOOTLOADER_MKSUNXI}" "${BOOTLOADER_BIN}"
  COMMENT "Generating bootloader.bin"
  VERBATIM)

get_filename_component(_compiler_dir "${CMAKE_C_COMPILER}" DIRECTORY)
get_filename_component(_compiler_name "${CMAKE_C_COMPILER}" NAME)
# Older builds could cache gcc.exe as the size tool.
if(BOOTLOADER_SIZE STREQUAL CMAKE_C_COMPILER)
  unset(BOOTLOADER_SIZE CACHE)
endif()
if(_compiler_name MATCHES "gcc(\\.exe)?$")
  string(REGEX REPLACE "gcc(\\.exe)?$" "size" _size_name "${_compiler_name}")
  find_program(BOOTLOADER_SIZE NAMES "${_size_name}" HINTS "${_compiler_dir}")
endif()
if(BOOTLOADER_SIZE)
  add_custom_command(TARGET suniv_bootloader POST_BUILD
    COMMAND "${BOOTLOADER_SIZE}" --format=gnu
            "$<TARGET_FILE:suniv_bootloader>"
    COMMENT "Bootloader size"
    VERBATIM)
endif()
