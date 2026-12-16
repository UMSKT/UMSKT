# This file is a part of the UMSKT Project
#
# Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# clang-retro toolchain for the freestanding 64-bit Windows build
# (Windows XP x64 and Server 2003 x64 and later, kernel32 only).
#
# clang-retro has no x64 XP configuration file. This file uses the headers
# and the kernel32 import library of the Vista x64 sysroot with the target
# x86_64-pc-windows5.2-gnu. CMakeLists.txt sets the PE subsystem version to
# 5.2, and the import check makes sure that the program uses only kernel32.
#
#   cmake -S . -B build-win-x64 -DCMAKE_BUILD_TYPE=Release \
#         -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/clang-retro-win-x64.cmake

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR AMD64)
# The common file uses this configuration file only to find clang-retro.
set(UMSKT_CLANG_RETRO_CONFIG vista-x64.cfg)
set(UMSKT_CLANG_RETRO_FLAGS "--target=x86_64-pc-windows5.2-gnu -fuse-ld=lld")
include("${CMAKE_CURRENT_LIST_DIR}/clang-retro-common.cmake")
string(APPEND CMAKE_C_FLAGS_INIT " --sysroot=${CLANG_RETRO_ROOT}/sysroots/win-vista-x64")
# libc++ headers: the libstdc++ headers hide malloc and free with -ffreestanding.
# The link uses -nostdlib, so clang does not use -stdlib there; do not warn.
string(APPEND CMAKE_CXX_FLAGS_INIT " --sysroot=${CLANG_RETRO_ROOT}/sysroots/win-vista-x64 -stdlib=libc++ -Wno-unused-command-line-argument")
string(APPEND CMAKE_EXE_LINKER_FLAGS_INIT " --sysroot=${CLANG_RETRO_ROOT}/sysroots/win-vista-x64")
set(CMAKE_RC_COMPILER "${CLANG_RETRO_ROOT}/bin/llvm-windres${UMSKT_EXE_SUFFIX}")
# llvm-windres does not read the configuration file. Give it the include
# folder of the sysroot for winresrc.h (else it looks in /usr/i686-w64-mingw32).
set(CMAKE_RC_FLAGS_INIT "-I ${CLANG_RETRO_ROOT}/sysroots/win-vista-x64/include")
