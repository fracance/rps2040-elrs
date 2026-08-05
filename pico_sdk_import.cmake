# Technical note: This file is used by CMake to locate and initialize the Raspberry Pi Pico SDK.
# It can pull PICO_SDK_PATH from environment or fetch it via FetchContent if not found.

if (TARGET pico_sdk)
    return()
endif()

# Check if PICO_SDK_PATH is set
if (NOT DEFINED ENV{PICO_SDK_PATH} AND NOT DEFINED PICO_SDK_PATH)
    set(PICO_SDK_PATH_DEFAULT "${CMAKE_CURRENT_LIST_DIR}/pico-sdk")
    if (EXISTS "${PICO_SDK_PATH_DEFAULT}")
        set(PICO_SDK_PATH "${PICO_SDK_PATH_DEFAULT}" CACHE PATH "Path to Pico SDK")
    else()
        message(STATUS "PICO_SDK_PATH not set; fetching pico-sdk automatically from GitHub...")
        include(FetchContent)
        FetchContent_Declare(
            pico_sdk
            GIT_REPOSITORY https://github.com/raspberrypi/pico-sdk.git
            GIT_TAG        1.5.1
            GIT_SUBMODULES_RECURSE ON
        )
        FetchContent_MakeAvailable(pico_sdk)
        set(PICO_SDK_PATH "${pico_sdk_SOURCE_DIR}" CACHE PATH "Path to Pico SDK" FORCE)
    endif()
else()
    if (DEFINED ENV{PICO_SDK_PATH})
        set(PICO_SDK_PATH "$ENV{PICO_SDK_PATH}" CACHE PATH "Path to Pico SDK")
    endif()
endif()

# Set PICO_SDK_INIT_CMAKE_FILE
set(PICO_SDK_INIT_CMAKE_FILE "${PICO_SDK_PATH}/external/pico_sdk_import.cmake")
if (EXISTS "${PICO_SDK_INIT_CMAKE_FILE}")
    include("${PICO_SDK_INIT_CMAKE_FILE}")
else()
    # Direct import fallback
    set(PICO_SDK_INIT_CMAKE_FILE "${PICO_SDK_PATH}/pico_sdk_init.cmake")
    if (EXISTS "${PICO_SDK_INIT_CMAKE_FILE}")
        include("${PICO_SDK_INIT_CMAKE_FILE}")
    else()
        message(FATAL_ERROR "Pico SDK not found at ${PICO_SDK_PATH}. Please check PICO_SDK_PATH setting.")
    endif()
endif()
