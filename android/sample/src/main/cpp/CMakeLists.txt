# A user's native test library: the test sources and the single header, nothing else.
cmake_minimum_required(VERSION 3.18)
project(kiotty_sample CXX)

get_filename_component(KIOTTY_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../../../../.. ABSOLUTE)

add_library(kiotty_sample SHARED ${KIOTTY_ROOT}/tests/system/android/sample_tests.cpp)
target_include_directories(kiotty_sample PRIVATE ${KIOTTY_ROOT}/include)
set_target_properties(kiotty_sample PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
target_compile_options(kiotty_sample PRIVATE -Wall -Wextra -Werror)

# Local JVM tests load the same library built for the host (DSN-26); the host compiler needs the JDK's jni.h.
if(NOT ANDROID)
    if(NOT KIOTTY_JNI_INCLUDE_DIRECTORY)
        message(FATAL_ERROR "Set KIOTTY_JNI_INCLUDE_DIRECTORY to the include directory of a JDK for the host build")
    endif()
    if(WIN32)
        set(KIOTTY_JNI_PLATFORM_DIRECTORY ${KIOTTY_JNI_INCLUDE_DIRECTORY}/win32)
        set_target_properties(kiotty_sample PROPERTIES PREFIX "")
        target_link_options(kiotty_sample PRIVATE -static)
    elseif(APPLE)
        set(KIOTTY_JNI_PLATFORM_DIRECTORY ${KIOTTY_JNI_INCLUDE_DIRECTORY}/darwin)
    else()
        set(KIOTTY_JNI_PLATFORM_DIRECTORY ${KIOTTY_JNI_INCLUDE_DIRECTORY}/linux)
    endif()
    target_include_directories(kiotty_sample PRIVATE ${KIOTTY_JNI_INCLUDE_DIRECTORY} ${KIOTTY_JNI_PLATFORM_DIRECTORY})
endif()
