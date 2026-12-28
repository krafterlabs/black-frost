# - Run by CTest: passes only if a program fails with the expected text.
# - A check that never fires may be switched off without anyone noticing.

execute_process(
    COMMAND ${BFROST_EMULATOR} "${BFROST_PROGRAM}"
    RESULT_VARIABLE BFROST_RESULT
    OUTPUT_VARIABLE BFROST_OUTPUT
    ERROR_VARIABLE BFROST_ERRORS)

if(BFROST_RESULT STREQUAL "0")
    message(FATAL_ERROR "${BFROST_PROGRAM} finished normally: the check it tests is off")
endif()

if(NOT "${BFROST_OUTPUT}${BFROST_ERRORS}" MATCHES "${BFROST_TEXT}")
    message(FATAL_ERROR
        "${BFROST_PROGRAM} failed for another reason: ${BFROST_RESULT}\n${BFROST_OUTPUT}${BFROST_ERRORS}")
endif()

if("${BFROST_OUTPUT}${BFROST_ERRORS}" MATCHES "survived")
    message(FATAL_ERROR "${BFROST_PROGRAM} ran past the fault: the check it tests is off")
endif()
