# SPDX-License-Identifier: MIT

if(NOT DEFINED OBJDUMP OR NOT DEFINED TARGET OR NOT DEFINED OUTPUT)
  message(FATAL_ERROR "objdump.cmake requires OBJDUMP, TARGET and OUTPUT")
endif()

execute_process(
  COMMAND "${OBJDUMP}" -D -S "${TARGET}"
  OUTPUT_FILE "${OUTPUT}"
  RESULT_VARIABLE _objdump_result)
if(NOT _objdump_result EQUAL 0)
  message(FATAL_ERROR "objdump failed with ${_objdump_result}")
endif()
