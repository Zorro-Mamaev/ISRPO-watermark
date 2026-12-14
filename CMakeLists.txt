cmake_minimum_required(VERSION 3.16)
project(BMPWatermark LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# BMP image module
add_library(bmp_image
    src/bmp_image.cpp
)

target_include_directories(bmp_image
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Watermark module
add_library(watermark
    src/watermark.cpp
)

target_link_libraries(watermark
    PUBLIC bmp_image
)

# Command-line application
add_executable(watermark_cli
    src/main.cpp
)

target_link_libraries(watermark_cli PRIVATE
    watermark
)

set_target_properties(watermark_cli PROPERTIES OUTPUT_NAME watermark)

# BMP image tests
add_executable(bmp_image_test
    tests/bmp_image_test.cpp
)

target_link_libraries(bmp_image_test PRIVATE
    bmp_image
)

# Watermark tests
add_executable(watermark_test
    tests/watermark_test.cpp
)

target_link_libraries(watermark_test PRIVATE
    watermark
)

# Compiler warnings
foreach(target bmp_image watermark watermark_cli bmp_image_test watermark_test)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()

# Testing
enable_testing()

add_test(
    NAME bmp_image_round_trip
    COMMAND bmp_image_test
)

add_test(
    NAME watermark_algorithm
    COMMAND watermark_test
)

add_test(
    NAME watermark_cli_integration
    COMMAND ${CMAKE_COMMAND}
        -DAPP=$<TARGET_FILE:watermark_cli>
        -DDATA_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/data
        -DOUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/cli_test_output
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.cmake
)
