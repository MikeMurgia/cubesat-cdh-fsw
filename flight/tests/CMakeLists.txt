include(FetchContent)
FetchContent_Declare(googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.15.2)
FetchContent_MakeAvailable(googletest)

add_executable(cdh_tests test_crc16.cpp test_ring_buffer.cpp test_ccsds.cpp test_command.cpp)
target_link_libraries(cdh_tests PRIVATE cdh_core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(cdh_tests)

if(CDH_ENABLE_COVERAGE)
  target_compile_options(cdh_tests PRIVATE --coverage -O0)
endif()
