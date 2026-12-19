# RumbleRosesReX - ReXGlue Recompiled Project
#
# SDK integration lives in cmake/rexglue.cmake.

cmake_minimum_required(VERSION 3.25)
project(rumble_roses_xx LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(RRXX_TU2 "Build against the Rumble Roses XX Title Update 2 XEX" OFF)
if(RRXX_TU2 AND ((RRXX_NATIVE_RENDERER AND NOT RRXX_NATIVE_HOOKS) OR
                 (RRXX_NATIVE_HOOKS AND NOT RRXX_NATIVE_RENDERER)))
    message(FATAL_ERROR "TU2 requires RRXX_NATIVE_RENDERER and RRXX_NATIVE_HOOKS both ON or both OFF")
endif()

include(cmake/rexglue.cmake)

# Sources
set(RUMBLEROSESXX_SOURCES
    src/main.cpp
    src/rumble_roses_xx_flags.cpp
    src/free_camera.cpp
    src/screenshot.cpp
    src/title_hooks.cpp
)

if(WIN32)
    add_executable(rumble_roses_xx WIN32 ${RUMBLEROSESXX_SOURCES})
else()
    add_executable(rumble_roses_xx ${RUMBLEROSESXX_SOURCES})
endif()

rexglue_setup_target(rumble_roses_xx GPU_PLUGINS xenos)
target_link_libraries(rumble_roses_xx PRIVATE windowscodecs shlwapi ole32)

if(RRXX_TU2)
    target_compile_definitions(rumble_roses_xx PRIVATE RRXX_TU2=1)
    set_target_properties(rumble_roses_xx PROPERTIES OUTPUT_NAME rumble_roses_xx_tu2)
endif()

# Native renderer (cmake/native_renderer.cmake): compiled in, picked at run time with
# rrxx_renderer (default native since RR-NR-12, emulated = fallback). build-game-v010-native.bat sets it (kept in the CMake cache).
option(RRXX_NATIVE_RENDERER "Compile in the native renderer scaffolding (RR-NR-4)" OFF)
if(RRXX_NATIVE_RENDERER)
    include(cmake/native_renderer.cmake)
    rrxx_add_native_renderer(rumble_roses_xx)
endif()
