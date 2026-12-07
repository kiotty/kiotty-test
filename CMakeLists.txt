cmake_minimum_required(VERSION 3.18)
project(kiotty_test LANGUAGES CXX)

add_library(kiotty_test INTERFACE)
target_include_directories(kiotty_test INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(kiotty_test INTERFACE cxx_std_17)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(KIOTTY_TEST_BUILD_CHECKS_DEFAULT ON)
else()
    set(KIOTTY_TEST_BUILD_CHECKS_DEFAULT OFF)
endif()
option(KIOTTY_TEST_BUILD_CHECKS "Build the self check programs in tests/" ${KIOTTY_TEST_BUILD_CHECKS_DEFAULT})

if(KIOTTY_TEST_BUILD_CHECKS)
    enable_testing()
    add_subdirectory(tests)
endif()
