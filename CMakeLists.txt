cmake_minimum_required(VERSION 3.20)
project(cubesat_cdh LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(CDH_ENABLE_COVERAGE "Instrument flight code and tests for coverage" OFF)

enable_testing()
add_subdirectory(flight)