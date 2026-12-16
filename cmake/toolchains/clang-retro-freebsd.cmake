# This file is a part of the UMSKT Project.
#
# Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# CMake toolchain file: FreeBSD 3.0 and later on 32-bit x86, with clang-retro
# (freebsd.cfg). The program is static and uses picolibc, the C library of the
# clang-retro FreeBSD sysroot. Refer to doc/BUILDING.md.

set(CMAKE_SYSTEM_NAME FreeBSD)
set(CMAKE_SYSTEM_PROCESSOR i386)
set(UMSKT_CLANG_RETRO_CONFIG freebsd.cfg)
include("${CMAKE_CURRENT_LIST_DIR}/clang-retro-common.cmake")

# The sysroot has no C++ standard library. UMSKT does not use it, nor
# exceptions or RTTI, so do not link libc++.
set(CMAKE_CXX_FLAGS_INIT "${CMAKE_CXX_FLAGS_INIT} -fno-exceptions -fno-rtti")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${CMAKE_EXE_LINKER_FLAGS_INIT} -nostdlib++")
set(UMSKT_CLANG_RETRO_FREEBSD ON)
