cmake_minimum_required(VERSION 3.18)
project(kiotty_check CXX)

get_filename_component(KIOTTY_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../../../../.. ABSOLUTE)

add_library(kiotty_check SHARED
    jni_entry.cpp
    report_probe.cpp
    long_value_tests.cpp
    case_tests.cpp
    ${KIOTTY_ROOT}/tests/unit/report_fail_tests.cpp)
target_include_directories(kiotty_check PRIVATE ${KIOTTY_ROOT}/include)
set_target_properties(kiotty_check PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
target_compile_options(kiotty_check PRIVATE
    -Wall -Wextra -Werror -Wconversion -Wsign-compare -Wshadow -Wswitch
    -fno-exceptions -fno-rtti -fstack-protector-strong -ffunction-sections -fdata-sections)
target_link_options(kiotty_check PRIVATE -Wl,--gc-sections)

if(NOT ANDROID)
    if(NOT KIOTTY_JNI_INCLUDE_DIRECTORY)
        message(FATAL_ERROR "Set KIOTTY_JNI_INCLUDE_DIRECTORY to the include directory of a JDK for the host build")
    endif()
    if(WIN32)
        set(KIOTTY_JNI_PLATFORM_DIRECTORY ${KIOTTY_JNI_INCLUDE_DIRECTORY}/win32)
        set_target_properties(kiotty_check PROPERTIES PREFIX "")
        target_link_options(kiotty_check PRIVATE -static)
    elseif(APPLE)
        set(KIOTTY_JNI_PLATFORM_DIRECTORY ${KIOTTY_JNI_INCLUDE_DIRECTORY}/darwin)
    else()
        set(KIOTTY_JNI_PLATFORM_DIRECTORY ${KIOTTY_JNI_INCLUDE_DIRECTORY}/linux)
    endif()
    target_include_directories(kiotty_check PRIVATE ${KIOTTY_JNI_INCLUDE_DIRECTORY} ${KIOTTY_JNI_PLATFORM_DIRECTORY})
endif()
