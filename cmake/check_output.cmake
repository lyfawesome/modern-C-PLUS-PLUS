set(arguments)
if(DEFINED ARGUMENT)
    list(APPEND arguments "${ARGUMENT}")
endif()
execute_process(
    COMMAND "${PROGRAM}" ${arguments}
    RESULT_VARIABLE status
    OUTPUT_VARIABLE actual
    ERROR_VARIABLE diagnostics
    ENCODING UTF-8
    TIMEOUT 45
)

if(NOT DEFINED EXPECTED_STATUS)
    set(EXPECTED_STATUS 0)
endif()
if(NOT status STREQUAL EXPECTED_STATUS)
    message(FATAL_ERROR "Program result: ${status}\nstdout:\n${actual}\nstderr:\n${diagnostics}")
endif()

set(expected_error "")
if(DEFINED EXPECTED_ERROR)
    file(READ "${EXPECTED_ERROR}" expected_error)
endif()
string(REPLACE "\r\n" "\n" diagnostics "${diagnostics}")
string(REPLACE "\r\n" "\n" expected_error "${expected_error}")
if(NOT diagnostics STREQUAL expected_error)
    message(FATAL_ERROR "stderr differs\nExpected:\n[${expected_error}]\nActual:\n[${diagnostics}]")
endif()

set(expected "")
if(DEFINED EXPECTED)
    file(READ "${EXPECTED}" expected)
endif()
string(REPLACE "\r\n" "\n" actual "${actual}")
string(REPLACE "\r\n" "\n" expected "${expected}")
if(NOT actual STREQUAL expected)
    message(FATAL_ERROR "stdout differs from ${EXPECTED}\nExpected:\n[${expected}]\nActual:\n[${actual}]")
endif()
if(NOT actual STREQUAL "")
    message("${actual}")
endif()
if(NOT diagnostics STREQUAL "")
    message("${diagnostics}")
endif()
