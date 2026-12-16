# This file is a part of the UMSKT Project
#
# Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# clang-retro toolchain for the freestanding 32-bit Windows build
# (Windows 95, 98, ME and NT 4.0 and later, kernel32 only).
#
#   cmake -S . -B build-win-x86 -DCMAKE_BUILD_TYPE=Release \
#         -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/clang-retro-win-x86.cmake

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86)
set(UMSKT_CLANG_RETRO_CONFIG win95.cfg)
include("${CMAKE_CURRENT_LIST_DIR}/clang-retro-common.cmake")
set(CMAKE_RC_COMPILER "${CLANG_RETRO_ROOT}/bin/llvm-windres${UMSKT_EXE_SUFFIX}")
# llvm-windres does not read the configuration file. Give it the include
# folder of the sysroot for winresrc.h (else it looks in /usr/i686-w64-mingw32).
set(CMAKE_RC_FLAGS_INIT "-I ${CLANG_RETRO_ROOT}/sysroots/win9x-msvcrt/include")
