add_library(cdh_core src/crc16.cpp src/ccsds.cpp src/command.cpp)
target_include_directories(cdh_core PUBLIC src)
target_compile_options(cdh_core PRIVATE -Wall -Wextra -Wpedantic -Werror -Wconversion -Wsign-conversion)

if(CDH_ENABLE_COVERAGE)
  target_compile_options(cdh_core PRIVATE --coverage -O0)
  target_link_options(cdh_core PUBLIC --coverage)
endif()

add_subdirectory(tests)