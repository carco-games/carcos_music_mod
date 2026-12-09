cmake_minimum_required(VERSION 3.26)
project(carcos_music_mod CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The Dusklight version to build against: a release tag (e.g. "v1.5.0") or a commit SHA.
if (NOT DUSKLIGHT_VERSION)
    set(DUSKLIGHT_VERSION "77705f8bb95ef7b7dca4675b149c4bcb6a48da34")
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

# Disable optional external codec dependencies for the initial build.
set(USE_MPEG OFF CACHE BOOL "" FORCE)
set(USE_VORBIS OFF CACHE BOOL "" FORCE)
set(USE_FFMPEG OFF CACHE BOOL "" FORCE)
set(USE_SPEEX OFF CACHE BOOL "" FORCE)
set(USE_CELT OFF CACHE BOOL "" FORCE)

# Disable standalone applications and plugins.
set(BUILD_CLI OFF CACHE BOOL "" FORCE)
set(BUILD_WINAMP OFF CACHE BOOL "" FORCE)
set(BUILD_XMPLAY OFF CACHE BOOL "" FORCE)
set(BUILD_FB2K OFF CACHE BOOL "" FORCE)

add_subdirectory(vendor/vgmstream EXCLUDE_FROM_ALL)

add_mod(carcos_music_mod
        FEATURES game fmt          # add webgpu for GfxService
        SOURCES 
            src/mod.cpp
            src/config.cpp
            src/defaults/carco_defaults.cpp
            src/defaults/wav_helpers.cpp
            src/hooks/hooks.cpp
            src/ui/ui.cpp
            src/ui/music_player.cpp
            src/Z2DxAudioLib/Z2DxDecoder.cpp
            src/Z2DxAudioLib/Z2DxStream.cpp
            src/Z2DxAudioLib/Z2DxStreamMgr.cpp
            vendor/miniaudio.c
        MOD_JSON mod.json
        RES_DIR res
)

target_link_libraries(carcos_music_mod PRIVATE libvgmstream)

if (UNIX AND NOT APPLE)
    target_link_libraries(carcos_music_mod PRIVATE
        pthread
        m
    )

    target_link_libraries(carcos_music_mod PRIVATE
        ${CMAKE_DL_LIBS}    
    )
endif()

target_include_directories(carcos_music_mod PRIVATE
    vendor
    vendor/vgmstream/src
    include/
    include/config
    include/ui
    include/Z2DxAudioLib
)

# For Testing
add_custom_target(copy_mod ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$ENV{APPDATA}/TwilitRealm/Dusklight/mods"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_BINARY_DIR}/mods/carcos_music_mod.dusk"
        "$ENV{APPDATA}/TwilitRealm/Dusklight/mods/carcos_music_mod.dusk"

    DEPENDS
        "${CMAKE_BINARY_DIR}/mods/carcos_music_mod.dusk"

    COMMENT "Copying carcos_music_mod.dusk to Dusklight mods folder"
)