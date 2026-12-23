cmake_minimum_required(VERSION 3.26)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# IOS needs to compile miniaudio as Objective-C
if (APPLE)
	enable_language(OBJC)

	set_source_files_properties(
		vendor/miniaudio.c
		PROPERTIES LANGUAGE OBJC
	)
endif()

if (NOT DEFINED CMAKE_BUILD_TYPE AND NOT DEFINED ENV{CMAKE_BUILD_TYPE})
    set(CMAKE_BUILD_TYPE "RelWithDebInfo" CACHE STRING "Build type")
endif ()

project(carcos_music_mod VERSION 0.9.0 LANGUAGES C CXX)

if (NOT DUSKLIGHT_VERSION)
    set(DUSKLIGHT_VERSION "v2.0.4")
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

configure_file(mod.json.in "${CMAKE_CURRENT_BINARY_DIR}/mod.json" @ONLY NEWLINE_STYLE LF)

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
        MOD_JSON "${CMAKE_CURRENT_BINARY_DIR}/mod.json"
        RES_DIR res
)

target_link_libraries(carcos_music_mod PRIVATE libvgmstream)

if (APPLE)
	target_link_libraries(carcos_music_mod PRIVATE
		"-framework AVFoundation"
		"-framework AudioToolbox"
		"-framework CoreFoundation"
		"-framework Foundation"
	)
endif()

if (UNIX AND NOT APPLE)
    target_link_libraries(carcos_music_mod PRIVATE
        m
				${CMAKE_DL_LIBS}
    )

		if (NOT ANDROID)
			find_package(Threads REQUIRED)
    target_link_libraries(carcos_music_mod PRIVATE Threads::Threads)
		endif()
endif()

target_include_directories(carcos_music_mod PRIVATE
    vendor
    vendor/vgmstream/src
    include/
    include/config
    include/ui
    include/Z2DxAudioLib
)