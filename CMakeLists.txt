cmake_minimum_required(VERSION 3.26)
project(carcos_music_mod CXX)

# The Dusklight version to build against: a release tag (e.g. "v1.5.0") or a commit SHA.
if (NOT DUSKLIGHT_VERSION)
    set(DUSKLIGHT_VERSION "6d3d9335bd23560c1d262a64d236697b41921465")
endif ()
# Fetches the Dusklight sources into ./dusklight and provides DUSKLIGHT_DIR.
# Use -DDUSKLIGHT_DIR= to point at an existing Dusklight checkout.
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/FetchDusklight.cmake")
add_subdirectory("${DUSKLIGHT_DIR}/sdk" dusklight-sdk EXCLUDE_FROM_ALL)

# Build vgmstream
set(BUILD_CLI OFF CACHE BOOL "" FORCE)

if (WIN32)
    set(BUILD_WINAMP OFF CACHE BOOL "" FORCE)
    set(BUILD_XMPLAY OFF CACHE BOOL "" FORCE)
    set(BUILD_FB2K OFF CACHE BOOL "" FORCE)
else()
    set(BUILD_V123 OFF CACHE BOOL "" FORCE)
    set(BUILD_AUDACIOUS OFF CACHE BOOL "" FORCE)
endif()

add_subdirectory(vendor/vgmstream EXCLUDE_FROM_ALL)

add_mod(carcos_music_mod
        FEATURES game fmt          # add webgpu for GfxService
        SOURCES 
            src/mod.cpp
            src/audio/audio_handler.cpp
            src/config/config.cpp
            src/defaults/carco_defaults.cpp
            src/hooks/hooks.cpp
            src/ui/ui.cpp
        MOD_JSON mod.json
)

target_link_libraries(carcos_music_mod PRIVATE libvgmstream)
target_include_directories(carcos_music_mod PRIVATE
    vendor
    vendor/vgmstream/src
)