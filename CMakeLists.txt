cmake_minimum_required(VERSION 3.16)
project(student1_bmp_module LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# BMP image module
add_library(bmp_image
    src/bmp_image.cpp
)

target_include_directories(bmp_image
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(bmp_image PRIVATE
    -Wall -Wextra -Wpedantic
)

# Watermark module
add_library(watermark
    src/watermark.cpp
)

target_link_libraries(watermark
    PUBLIC bmp_image
)

target_compile_options(watermark PRIVATE
    -Wall -Wextra -Wpedantic
)

# BMP image tests
add_executable(bmp_image_test
    tests/bmp_image_test.cpp
)

target_link_libraries(bmp_image_test PRIVATE
    bmp_image
)

target_compile_options(bmp_image_test PRIVATE
    -Wall -Wextra -Wpedantic
)

# Watermark tests
add_executable(watermark_test
    tests/watermark_test.cpp
)

target_link_libraries(watermark_test PRIVATE
    watermark
)

target_compile_options(watermark_test PRIVATE
    -Wall -Wextra -Wpedantic
)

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
