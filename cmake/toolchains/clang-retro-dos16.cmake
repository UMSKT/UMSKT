# This file is a part of the UMSKT Project
#
# Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# clang-retro toolchain for the 16-bit MS-DOS build (i8086-pc-msdos).
# The program is a real-mode MZ executable. It needs no DOS extender.
#
#   cmake -S . -B build-dos16 -DCMAKE_BUILD_TYPE=Release \
#         -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/clang-retro-dos16.cmake
#
# UMSKT_DOS16_MODEL selects the memory model (default: huge). The embedded
# keys.json is larger than 64 KiB, and only the huge model has a 32-bit
# size_t and objects larger than one segment.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR i8086)
set(UMSKT_CLANG_RETRO_CONFIG dos.cfg)
if (NOT UMSKT_DOS16_MODEL)
    set(UMSKT_DOS16_MODEL huge)
endif()
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES UMSKT_DOS16_MODEL)
set(UMSKT_CLANG_RETRO_FLAGS "--config=dos.cfg -mcmodel=${UMSKT_DOS16_MODEL}")
include("${CMAKE_CURRENT_LIST_DIR}/clang-retro-common.cmake")
set(CMAKE_EXECUTABLE_SUFFIX ".exe")
set(UMSKT_CLANG_RETRO_DOS ON)
set(UMSKT_CLANG_RETRO_DOS16 ON)
