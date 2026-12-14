file(MAKE_DIRECTORY "${OUTPUT_DIR}")
set(result "${OUTPUT_DIR}/result.bmp")

execute_process(
    COMMAND "${APP}" "${DATA_DIR}/original.bmp" "${DATA_DIR}/watermark.bmp" "${result}" 0.5
    RESULT_VARIABLE status
)
if(NOT status STREQUAL "0")
    message(FATAL_ERROR "Watermark command failed: ${status}")
endif()

execute_process(
    COMMAND "${CMAKE_COMMAND}" -E compare_files "${result}" "${DATA_DIR}/expected.bmp"
    RESULT_VARIABLE status
)
if(NOT status STREQUAL "0")
    message(FATAL_ERROR "Output BMP differs from expected.bmp")
endif()

function(expect_failure)
    execute_process(COMMAND "${APP}" ${ARGN} RESULT_VARIABLE status)
    if(NOT status STREQUAL "1")
        message(FATAL_ERROR "Expected exit code 1, got ${status}: ${ARGN}")
    endif()
endfunction()

expect_failure()
expect_failure("${OUTPUT_DIR}/missing.bmp" "${DATA_DIR}/watermark.bmp" "${result}")
expect_failure("${DATA_DIR}/original.bmp" "${DATA_DIR}/watermark.bmp" "${result}" 1.5)
