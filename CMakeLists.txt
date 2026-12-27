cmake_minimum_required(VERSION 3.22)

project(probe_mod LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT ANDROID)
    message(FATAL_ERROR
        "probe_mod is an Android target. Configure with the NDK toolchain file "
        "and -DANDROID_ABI=arm64-v8a.")
endif()

set(PRELOADER_ANDROID_ROOT "" CACHE PATH
    "Path to a checkout of https://github.com/LiteLDev/preloader-android")

if(NOT EXISTS "${PRELOADER_ANDROID_ROOT}/include/pl/Mod.hpp")
    message(FATAL_ERROR
        "Set -DPRELOADER_ANDROID_ROOT=<preloader-android checkout>. "
        "Missing: ${PRELOADER_ANDROID_ROOT}/include/pl/Mod.hpp")
endif()

if(NOT TARGET preloader)
    add_subdirectory("${PRELOADER_ANDROID_ROOT}"
                     "${CMAKE_BINARY_DIR}/_preloader_android")
endif()

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/out/${ANDROID_ABI}")

find_library(PROBE_LOG_LIB log)

add_library(probe_mod SHARED src/ProbeMod.cpp)
set_target_properties(probe_mod PROPERTIES OUTPUT_NAME "probe_mod")

target_include_directories(probe_mod PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/src"
    "${PRELOADER_ANDROID_ROOT}/include")

target_compile_options(probe_mod PRIVATE
    -Wall -Wextra -Wpedantic
    -fvisibility=hidden -fvisibility-inlines-hidden)

target_link_libraries(probe_mod PRIVATE preloader)
if(PROBE_LOG_LIB)
    target_link_libraries(probe_mod PRIVATE "${PROBE_LOG_LIB}")
endif()
