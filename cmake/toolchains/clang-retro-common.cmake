# This file is a part of the UMSKT Project
#
# Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# Shared part of the clang-retro toolchain files. Do not use this file
# alone: use one of the clang-retro-*.cmake files in this folder.
#
# The toolchain files find clang-retro in this order:
#   1. The CLANG_RETRO_ROOT CMake variable.
#   2. The CLANG_RETRO_ROOT environment variable.
#   3. The folder of the first "clang" on PATH that has a clang-retro
#      configuration file next to it.
#   4. $HOME/.local/opt/clang-retro and /opt/clang-retro, the folders of
#      the clang-retro install script.

if (NOT UMSKT_CLANG_RETRO_CONFIG)
    message(FATAL_ERROR "[UMSKT] Set UMSKT_CLANG_RETRO_CONFIG before you include clang-retro-common.cmake")
endif()

if (NOT CLANG_RETRO_ROOT AND DEFINED ENV{CLANG_RETRO_ROOT})
    set(CLANG_RETRO_ROOT "$ENV{CLANG_RETRO_ROOT}")
endif()
if (NOT CLANG_RETRO_ROOT)
    find_program(UMSKT_CLANG_RETRO_CLANG NAMES clang NO_CACHE)
    if (UMSKT_CLANG_RETRO_CLANG)
        get_filename_component(UMSKT_CLANG_RETRO_BIN "${UMSKT_CLANG_RETRO_CLANG}" DIRECTORY)
        if (EXISTS "${UMSKT_CLANG_RETRO_BIN}/${UMSKT_CLANG_RETRO_CONFIG}")
            get_filename_component(CLANG_RETRO_ROOT "${UMSKT_CLANG_RETRO_BIN}" DIRECTORY)
        endif()
    endif()
endif()
if (NOT CLANG_RETRO_ROOT)
    foreach (UMSKT_CANDIDATE "$ENV{HOME}/.local/opt/clang-retro" "/opt/clang-retro")
        if (EXISTS "${UMSKT_CANDIDATE}/bin/${UMSKT_CLANG_RETRO_CONFIG}")
            set(CLANG_RETRO_ROOT "${UMSKT_CANDIDATE}")
            break()
        endif()
    endforeach()
endif()
if (NOT CLANG_RETRO_ROOT OR NOT EXISTS "${CLANG_RETRO_ROOT}/bin/${UMSKT_CLANG_RETRO_CONFIG}")
    message(FATAL_ERROR "[UMSKT] clang-retro with ${UMSKT_CLANG_RETRO_CONFIG} not found. Set CLANG_RETRO_ROOT.")
endif()
set(CLANG_RETRO_ROOT "${CLANG_RETRO_ROOT}" CACHE PATH "clang-retro installation folder")

# Pass the root to try_compile projects, which read this file again.
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES CLANG_RETRO_ROOT)

if (CMAKE_HOST_WIN32)
    set(UMSKT_EXE_SUFFIX ".exe")
else()
    set(UMSKT_EXE_SUFFIX "")
endif()

set(CMAKE_C_COMPILER "${CLANG_RETRO_ROOT}/bin/clang${UMSKT_EXE_SUFFIX}")
set(CMAKE_CXX_COMPILER "${CLANG_RETRO_ROOT}/bin/clang++${UMSKT_EXE_SUFFIX}")
set(CMAKE_AR "${CLANG_RETRO_ROOT}/bin/llvm-ar${UMSKT_EXE_SUFFIX}" CACHE FILEPATH "Archiver")
set(CMAKE_RANLIB "${CLANG_RETRO_ROOT}/bin/llvm-ranlib${UMSKT_EXE_SUFFIX}" CACHE FILEPATH "Ranlib")
set(CMAKE_OBJDUMP "${CLANG_RETRO_ROOT}/bin/llvm-objdump${UMSKT_EXE_SUFFIX}" CACHE FILEPATH "Objdump")

# UMSKT_CLANG_RETRO_FLAGS replaces the --config option when a toolchain
# file needs a target that has no clang-retro configuration file.
if (UMSKT_CLANG_RETRO_FLAGS)
    set(UMSKT_CLANG_RETRO_DRIVER_FLAGS "${UMSKT_CLANG_RETRO_FLAGS}")
else()
    set(UMSKT_CLANG_RETRO_DRIVER_FLAGS "--config=${UMSKT_CLANG_RETRO_CONFIG}")
endif()
set(CMAKE_C_FLAGS_INIT "${UMSKT_CLANG_RETRO_DRIVER_FLAGS}")
set(CMAKE_CXX_FLAGS_INIT "${UMSKT_CLANG_RETRO_DRIVER_FLAGS}")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${UMSKT_CLANG_RETRO_DRIVER_FLAGS}")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

set(UMSKT_CLANG_RETRO ON)
