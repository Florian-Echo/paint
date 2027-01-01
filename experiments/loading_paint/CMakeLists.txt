cmake_minimum_required(VERSION 3.6)
project(PaintLoadingPreview LANGUAGES CXX)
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
    hp7.cpp hp8.cpp hp9.cpp hp10.cpp hp11.cpp hp12.cpp hp13.cpp hp14.cpp hp15.cpp hp16.cpp)
add_executable(PaintLoadingPreview ${PAINT_SOURCES})
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(PaintLoadingPreview PRIVATE $<$<CONFIG:Release>:-O2>)
endif()

# Only stable standard headers are precompiled; no Paint-specific or SDL
# headers, no unity build, no runtime behavior or optimization flag changes.
# CMake 3.20 and Clang/GCC support PCH; preserve a simple fallback for older
# versions or Cxxdroid packaging/toolchain configurations which reject PCH.
option(PAINT_ENABLE_PCH "Precompile shared C++ standard library headers" ON)
if(PAINT_ENABLE_PCH AND COMMAND target_precompile_headers AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_precompile_headers(PaintLoadingPreview PRIVATE
        <algorithm> <array> <atomic> <chrono> <cmath> <cstdio> <cstdint> <cstring>
        <deque> <fstream> <memory> <random> <sstream> <string> <thread> <utility> <vector>)
    message(STATUS "Paint: standard-library PCH enabled (PAINT_ENABLE_PCH=ON)")
else()
    message(STATUS "Paint: regular per-file compilation (PCH disabled or unsupported)")
endif()

# Match the bundled Cxxdroid HelloGLES project, using its SDL2 package and
# installed toolchain rather than hard-coding Android sysroot paths.
find_package(SDL2 REQUIRED)
if(TARGET SDL2::SDL2main)
    target_link_libraries(PaintLoadingPreview PRIVATE SDL2::SDL2main)
endif()
if(TARGET SDL2::SDL2)
    target_link_libraries(PaintLoadingPreview PRIVATE SDL2::SDL2)
elseif(TARGET SDL2::SDL2-static)
    target_link_libraries(PaintLoadingPreview PRIVATE SDL2::SDL2-static)
else()
    target_include_directories(PaintLoadingPreview PRIVATE ${SDL2_INCLUDE_DIRS})
    target_link_libraries(PaintLoadingPreview PRIVATE ${SDL2_LIBRARIES})
endif()

# Enable font support only if both headers and link libraries were located.
# Cxxdroid SDL2_ttf packaging can vary; built-in glyphs remain usable.
option(PAINT_ENABLE_TTF "Use SDL2_ttf when available" ON)
if(PAINT_ENABLE_TTF)
    find_package(SDL2_ttf QUIET)
    if(TARGET SDL2_ttf::SDL2_ttf)
        target_link_libraries(PaintLoadingPreview PRIVATE SDL2_ttf::SDL2_ttf)
        target_compile_definitions(PaintLoadingPreview PRIVATE PAINT_TTF=1)
    elseif(TARGET SDL2_ttf::SDL2_ttf-static)
        target_link_libraries(PaintLoadingPreview PRIVATE SDL2_ttf::SDL2_ttf-static)
        target_compile_definitions(PaintLoadingPreview PRIVATE PAINT_TTF=1)
    elseif(SDL2_TTF_LIBRARIES AND SDL2_TTF_INCLUDE_DIRS)
        target_include_directories(PaintLoadingPreview PRIVATE ${SDL2_TTF_INCLUDE_DIRS})
        target_link_libraries(PaintLoadingPreview PRIVATE ${SDL2_TTF_LIBRARIES})
        target_compile_definitions(PaintLoadingPreview PRIVATE PAINT_TTF=1)
    else()
        find_package(PkgConfig QUIET)
        if(PKG_CONFIG_FOUND)
            pkg_check_modules(PAINT_TTF QUIET IMPORTED_TARGET SDL2_ttf)
            if(TARGET PkgConfig::PAINT_TTF)
                target_link_libraries(PaintLoadingPreview PRIVATE PkgConfig::PAINT_TTF)
                target_compile_definitions(PaintLoadingPreview PRIVATE PAINT_TTF=1)
            endif()
        endif()
    endif()
endif()


# The app can run even if this target is disabled or runtime loading is denied.
find_package(Threads REQUIRED)
target_link_libraries(PaintLoadingPreview PRIVATE Threads::Threads)
option(PAINT_BUILD_CODEC_MODULE "Build optional CRC codec module" ON)
if(PAINT_BUILD_CODEC_MODULE)
    add_library(paint_codec SHARED codec_module.cpp)
    set_target_properties(paint_codec PROPERTIES CXX_VISIBILITY_PRESET hidden)
    add_dependencies(PaintLoadingPreview paint_codec)
    target_compile_definitions(PaintLoadingPreview PRIVATE PAINT_CODEC_PATH="$<TARGET_FILE:paint_codec>")
endif()
