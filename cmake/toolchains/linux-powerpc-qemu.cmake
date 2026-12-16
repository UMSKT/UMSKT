# This file is a part of the UMSKT Project.
#
# Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# 32-bit big-endian PowerPC Linux, compiled with clang on an x86_64 Linux
# computer. The unit tests run in qemu-ppc. Use it to find byte-order errors
# before they get to the classic Mac OS and Mac OS X (PowerPC) builds.
#
# Requirements (Ubuntu): clang, g++-powerpc-linux-gnu (the C and C++
# libraries and headers), qemu-user.
#
#   cmake -S . -B build-ppc -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/linux-powerpc-qemu.cmake \
#         -DUMSKT_BUILD_TESTS=ON
#   cmake --build build-ppc && ctest --test-dir build-ppc

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR powerpc)

set(UMSKT_PPC_TRIPLE powerpc-linux-gnu)
set(UMSKT_PPC_SYSROOT /usr/${UMSKT_PPC_TRIPLE})

set(CMAKE_C_COMPILER clang)
set(CMAKE_CXX_COMPILER clang++)
set(CMAKE_C_COMPILER_TARGET ${UMSKT_PPC_TRIPLE})
set(CMAKE_CXX_COMPILER_TARGET ${UMSKT_PPC_TRIPLE})

# Find the start files and libraries of the PowerPC sysroot first. Without
# this, clang can find the i386 files in /usr/lib32 and the link fails.
set(CMAKE_EXE_LINKER_FLAGS_INIT "-B${UMSKT_PPC_SYSROOT}/lib -L${UMSKT_PPC_SYSROOT}/lib")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-B${UMSKT_PPC_SYSROOT}/lib -L${UMSKT_PPC_SYSROOT}/lib")

# CTest and GoogleTest discovery run the test programs in qemu-ppc.
set(CMAKE_CROSSCOMPILING_EMULATOR qemu-ppc -L ${UMSKT_PPC_SYSROOT})

set(CMAKE_FIND_ROOT_PATH ${UMSKT_PPC_SYSROOT})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
