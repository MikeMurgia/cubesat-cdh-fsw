cmake_minimum_required(VERSION 3.20)
project(cubesat_cdh LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(cdh_core src/crc16.cpp)
target_include_directories(cdh_core PUBLIC src)
target_compile_options(cdh_core PRIVATE -Wall -Wextra -Wpedantic -Werror -Wconversion -Wsign-conversion)
enable_testing()
add_subdirectory(tests)