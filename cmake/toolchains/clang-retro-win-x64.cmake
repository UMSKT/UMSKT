# This file is a part of the UMSKT Project
#
# Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# clang-retro toolchain for the freestanding 64-bit Windows build
# (Windows XP x64 and Server 2003 x64 and later, kernel32 only).
#
#   cmake -S . -B build-win-x64 -DCMAKE_BUILD_TYPE=Release \
#         -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/clang-retro-win-x64.cmake

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR AMD64)
set(UMSKT_CLANG_RETRO_CONFIG winxp-x64.cfg)
include("${CMAKE_CURRENT_LIST_DIR}/clang-retro-common.cmake")
set(CMAKE_RC_COMPILER "${CLANG_RETRO_ROOT}/bin/llvm-windres${UMSKT_EXE_SUFFIX}")
# llvm-windres does not read the configuration file. Give it the include
# folder of the sysroot for winresrc.h (else it looks in /usr/i686-w64-mingw32).
set(CMAKE_RC_FLAGS_INIT "-I ${CLANG_RETRO_ROOT}/sysroots/winxp-x64/include")
