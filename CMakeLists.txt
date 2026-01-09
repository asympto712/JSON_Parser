cmake_minimum_required(VERSION 3.14)
set(CMAKE_CXX_STANDARD 20)
project(json_parser)

find_package(GTest CONFIG REQUIRED)
add_executable(a src/json_parser.cxx src/main.cxx)
add_executable(test src/json_parser.cxx test/unit_test.cxx include/gtest.h)

target_include_directories(test PRIVATE include)
target_link_libraries(test PRIVATE GTest::gtest GTest::gtest_main)