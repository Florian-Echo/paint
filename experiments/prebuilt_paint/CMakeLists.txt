cmake_minimum_required(VERSION 3.6)
project(PaintPrebuiltPreview LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Explicit translation units: do not include .cpp files or use a unity build.
set(PAINT_SOURCES
    paint.cpp hp2.cpp hp3.cpp hp4.cpp hp5.cpp hp6.cpp
    hp7.cpp hp9.cpp hp10.cpp hp11.cpp hp12.cpp hp13.cpp hp14.cpp hp15.cpp)
list(REMOVE_ITEM PAINT_SOURCES hp5.cpp)
# Development-only in-app Test Center. Default OFF: the production build
# contains no test implementation, entrance, or fixtures.
option(PAINT_ENABLE_TEST_CENTER "Build the development in-app Test Center" OFF)
set(PAINT_TEST_BUILD_ID "" CACHE STRING
    "Explicit Test Center build/report id (short ASCII, no paths/credentials); empty derives from git")
if(PAINT_ENABLE_TEST_CENTER)
    list(APPEND PAINT_SOURCES test_center.cpp test_center_ui.cpp)
endif()
option(PAINT_USE_PREBUILT "Use Android ARM64 prebuilt archive and CRC module" ON)
if(PAINT_USE_PREBUILT)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/libpaint_core.a")
        message(FATAL_ERROR "Missing libpaint_core.a; download the prebuilt project files")
    endif()
    add_library(paint_core STATIC IMPORTED)
    set_target_properties(paint_core PROPERTIES IMPORTED_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/libpaint_core.a")
    message(STATUS "Paint: using prebuilt hp5, hp8, hp16 (Android ARM64)")
else()
    list(APPEND PAINT_SOURCES hp5.cpp hp8.cpp hp16.cpp)
    message(STATUS "Paint: rebuilding modules from source")
endif()
add_executable(PaintPrebuiltPreview ${PAINT_SOURCES})
# The project PCH wrapper is generated into the build directory, so the target
# needs the source directory on its include path to resolve "hpN.hpp" from it.
# Without this, PAINT_PCH_MODE=PROJECT fails to find the project headers.
target_include_directories(PaintPrebuiltPreview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
if(PAINT_ENABLE_TEST_CENTER)
    # Build/report identifier. Prefer the explicit integrator-provided id;
    # otherwise derive a short git HEAD only when it is a valid hex hash and
    # the tree is clean (a modified checkout gets a -dirty suffix rather than
    # claiming a clean commit identity). Never record paths or credentials.
    set(PAINT_TEST_GIT_HEAD "")
    if(NOT PAINT_TEST_BUILD_ID STREQUAL "")
        set(PAINT_TEST_GIT_HEAD "${PAINT_TEST_BUILD_ID}")
    else()
        find_package(Git QUIET)
        if(GIT_FOUND)
            execute_process(COMMAND ${GIT_EXECUTABLE} rev-parse --short HEAD
                WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
                OUTPUT_VARIABLE _PAINT_GIT_HEAD
                OUTPUT_STRIP_TRAILING_WHITESPACE
                ERROR_QUIET RESULT_VARIABLE _PAINT_GIT_RC)
            if(_PAINT_GIT_RC EQUAL 0 AND _PAINT_GIT_HEAD MATCHES "^[0-9a-fA-F]+$")
                set(PAINT_TEST_GIT_HEAD "${_PAINT_GIT_HEAD}")
                execute_process(COMMAND ${GIT_EXECUTABLE} status --porcelain
                    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
                    OUTPUT_VARIABLE _PAINT_GIT_STATUS
                    OUTPUT_STRIP_TRAILING_WHITESPACE
                    ERROR_QUIET RESULT_VARIABLE _PAINT_GIT_STATUS_RC)
                if(NOT _PAINT_GIT_STATUS_RC EQUAL 0 OR NOT _PAINT_GIT_STATUS STREQUAL "")
                    set(PAINT_TEST_GIT_HEAD "${PAINT_TEST_GIT_HEAD}-dirty")
                endif()
            endif()
        endif()
    endif()
    if(PAINT_TEST_GIT_HEAD STREQUAL "")
        set(PAINT_TEST_GIT_HEAD "unknown")
    endif()
    target_compile_definitions(PaintPrebuiltPreview PRIVATE
        PAINT_TEST_CENTER=1
        PAINT_TEST_GIT_HEAD="${PAINT_TEST_GIT_HEAD}")
    message(STATUS "Paint: Test Center enabled (PAINT_ENABLE_TEST_CENTER=ON, build ${PAINT_TEST_GIT_HEAD})")
endif()
if(PAINT_USE_PREBUILT)
    target_link_libraries(PaintPrebuiltPreview PRIVATE paint_core ${CMAKE_DL_LIBS})
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(PaintPrebuiltPreview PRIVATE $<$<CONFIG:Release>:-O2>)
endif()

# Optional PCH. STDLIB keeps the original scope (standard library only).
# PROJECT additionally precompiles SDL2 and the Paint header chain, which is
# where most of the repeated parsing comes from. No unity build, no change to
# Release -O2, no change to runtime behaviour. The fallback is unchanged so a
# toolchain that rejects PCH still builds per file.
option(PAINT_ENABLE_PCH "Enable precompiled headers" ON)
set(PAINT_PCH_MODE "STDLIB" CACHE STRING "PCH scope: STDLIB or PROJECT")
set_property(CACHE PAINT_PCH_MODE PROPERTY STRINGS STDLIB PROJECT)
if(PAINT_ENABLE_PCH AND COMMAND target_precompile_headers AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    if(PAINT_PCH_MODE STREQUAL "PROJECT")
        # The wrapper lives in the build directory so the source tree and the
        # download list stay unchanged. It keeps the __has_include spelling
        # of SDL.h in one place.
        set(PAINT_PCH_WRAPPER "${CMAKE_CURRENT_BINARY_DIR}/paint_pch_project.hpp")
        set(PAINT_PCH_WRAPPER_CONTENT [=[
#pragma once
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#include "hp1.hpp"
#include "hp2.hpp"
#include "hp3.hpp"
#include "hp4.hpp"
#include "hp5.hpp"
#include "hp6.hpp"
#include "hp7.hpp"
#include "hp8.hpp"
#include "hp9.hpp"
#include "hp13.hpp"
#include "hp16.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <deque>
#include <fstream>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>
]=])
        # Rewrite only when the content actually changes. An unconditional
        # file(WRITE) refreshes the timestamp on every configure run, which
        # makes CMake rebuild the PCH even when nothing changed.
        set(PAINT_PCH_WRAPPER_STALE TRUE)
        if(EXISTS "${PAINT_PCH_WRAPPER}")
            file(READ "${PAINT_PCH_WRAPPER}" PAINT_PCH_WRAPPER_ON_DISK)
            if(PAINT_PCH_WRAPPER_ON_DISK STREQUAL PAINT_PCH_WRAPPER_CONTENT)
                set(PAINT_PCH_WRAPPER_STALE FALSE)
            endif()
        endif()
        if(PAINT_PCH_WRAPPER_STALE)
            file(WRITE "${PAINT_PCH_WRAPPER}" "${PAINT_PCH_WRAPPER_CONTENT}")
            message(STATUS "Paint: project PCH wrapper written")
        else()
            message(STATUS "Paint: project PCH wrapper unchanged (PCH stays valid)")
        endif()
        target_precompile_headers(PaintPrebuiltPreview PRIVATE "${PAINT_PCH_WRAPPER}")
        message(STATUS "Paint: project PCH enabled (SDL2 + Paint headers + standard library)")
    else()
        target_precompile_headers(PaintPrebuiltPreview PRIVATE
            <algorithm> <array> <atomic> <chrono> <cmath> <cstdio> <cstdint> <cstring>
            <deque> <fstream> <memory> <random> <sstream> <string> <thread> <utility> <vector>)
        message(STATUS "Paint: standard-library PCH enabled (PAINT_PCH_MODE=STDLIB)")
    endif()
else()
    message(STATUS "Paint: regular per-file compilation (PCH disabled or unsupported)")
endif()

# Match the bundled Cxxdroid HelloGLES project, using its SDL2 package and
# installed toolchain rather than hard-coding Android sysroot paths.
find_package(SDL2 REQUIRED)
if(TARGET SDL2::SDL2main)
    target_link_libraries(PaintPrebuiltPreview PRIVATE SDL2::SDL2main)
endif()
if(TARGET SDL2::SDL2)
    target_link_libraries(PaintPrebuiltPreview PRIVATE SDL2::SDL2)
elseif(TARGET SDL2::SDL2-static)
    target_link_libraries(PaintPrebuiltPreview PRIVATE SDL2::SDL2-static)
else()
    target_include_directories(PaintPrebuiltPreview PRIVATE ${SDL2_INCLUDE_DIRS})
    target_link_libraries(PaintPrebuiltPreview PRIVATE ${SDL2_LIBRARIES})
endif()

# Enable font support only if both headers and link libraries were located.
# Cxxdroid SDL2_ttf packaging can vary; built-in glyphs remain usable.
option(PAINT_ENABLE_TTF "Use SDL2_ttf when available" ON)
if(PAINT_ENABLE_TTF)
    find_package(SDL2_ttf QUIET)
    if(TARGET SDL2_ttf::SDL2_ttf)
        target_link_libraries(PaintPrebuiltPreview PRIVATE SDL2_ttf::SDL2_ttf)
        target_compile_definitions(PaintPrebuiltPreview PRIVATE PAINT_TTF=1)
    elseif(TARGET SDL2_ttf::SDL2_ttf-static)
        target_link_libraries(PaintPrebuiltPreview PRIVATE SDL2_ttf::SDL2_ttf-static)
        target_compile_definitions(PaintPrebuiltPreview PRIVATE PAINT_TTF=1)
    elseif(SDL2_TTF_LIBRARIES AND SDL2_TTF_INCLUDE_DIRS)
        target_include_directories(PaintPrebuiltPreview PRIVATE ${SDL2_TTF_INCLUDE_DIRS})
        target_link_libraries(PaintPrebuiltPreview PRIVATE ${SDL2_TTF_LIBRARIES})
        target_compile_definitions(PaintPrebuiltPreview PRIVATE PAINT_TTF=1)
    else()
        find_package(PkgConfig QUIET)
        if(PKG_CONFIG_FOUND)
            pkg_check_modules(PAINT_TTF QUIET IMPORTED_TARGET SDL2_ttf)
            if(TARGET PkgConfig::PAINT_TTF)
                target_link_libraries(PaintPrebuiltPreview PRIVATE PkgConfig::PAINT_TTF)
                target_compile_definitions(PaintPrebuiltPreview PRIVATE PAINT_TTF=1)
            endif()
        endif()
    endif()
endif()


# The app can run even if this target is disabled or runtime loading is denied.
find_package(Threads REQUIRED)
target_link_libraries(PaintPrebuiltPreview PRIVATE Threads::Threads)
option(PAINT_BUILD_CODEC_MODULE "Build optional CRC codec module" ON)
if(PAINT_BUILD_CODEC_MODULE)
    if(PAINT_USE_PREBUILT)
        if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/libpaint_codec.so")
            message(FATAL_ERROR "Missing libpaint_codec.so; download the prebuilt project files")
        endif()
        configure_file(libpaint_codec.so "${CMAKE_CURRENT_BINARY_DIR}/libpaint_codec.so" COPYONLY)
        target_compile_definitions(PaintPrebuiltPreview PRIVATE PAINT_CODEC_PATH="${CMAKE_CURRENT_BINARY_DIR}/libpaint_codec.so")
    else()
        add_library(paint_codec SHARED codec_module.cpp)
        set_target_properties(paint_codec PROPERTIES CXX_VISIBILITY_PRESET hidden)
        add_dependencies(PaintPrebuiltPreview paint_codec)
        target_compile_definitions(PaintPrebuiltPreview PRIVATE PAINT_CODEC_PATH="$<TARGET_FILE:paint_codec>")
    endif()
endif()

