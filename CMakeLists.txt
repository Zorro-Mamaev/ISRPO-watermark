cmake_minimum_required(VERSION 3.16)
project(student1_bmp_module LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(bmp_image src/bmp_image.cpp)
target_include_directories(bmp_image PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(bmp_image PRIVATE -Wall -Wextra -Wpedantic)

add_executable(bmp_image_test tests/bmp_image_test.cpp)
target_link_libraries(bmp_image_test PRIVATE bmp_image)
target_compile_options(bmp_image_test PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()
add_test(NAME bmp_image_round_trip COMMAND bmp_image_test)
