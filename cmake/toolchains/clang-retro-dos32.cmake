# This file is a part of the UMSKT Project
#
# Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# clang-retro toolchain for the 32-bit MS-DOS build (i386-pc-msdos).
# The program is a flat 32-bit LE executable with the DOS/32A extender as
# its stub, so it needs no other file (no CWSDPMI).
#
#   cmake -S . -B build-dos -DCMAKE_BUILD_TYPE=Release \
#         -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/clang-retro-dos32.cmake

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR i386)
set(UMSKT_CLANG_RETRO_CONFIG dos32.cfg)
include("${CMAKE_CURRENT_LIST_DIR}/clang-retro-common.cmake")
set(CMAKE_EXECUTABLE_SUFFIX ".exe")
set(UMSKT_CLANG_RETRO_DOS ON)
