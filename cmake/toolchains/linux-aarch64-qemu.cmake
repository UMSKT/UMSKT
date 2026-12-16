# This file is a part of the UMSKT Project.
#
# Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# 64-bit ARM (AArch64) Linux, compiled with clang on an x86_64 Linux
# computer. The unit tests run in qemu-aarch64. Use it to test the 64-bit
# BN kernels on a processor with no 128 / 64 bit division instruction.
#
# Requirements (Ubuntu): clang, g++-aarch64-linux-gnu (the C and C++
# libraries and headers), qemu-user.
#
#   cmake -S . -B build-arm64 -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/linux-aarch64-qemu.cmake \
#         -DUMSKT_BUILD_TESTS=ON
#   cmake --build build-arm64 && ctest --test-dir build-arm64

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

set(UMSKT_ARM64_TRIPLE aarch64-linux-gnu)
set(UMSKT_ARM64_SYSROOT /usr/${UMSKT_ARM64_TRIPLE})

set(CMAKE_C_COMPILER clang)
set(CMAKE_CXX_COMPILER clang++)
set(CMAKE_C_COMPILER_TARGET ${UMSKT_ARM64_TRIPLE})
set(CMAKE_CXX_COMPILER_TARGET ${UMSKT_ARM64_TRIPLE})

# Find the start files and libraries of the AArch64 sysroot first.
set(CMAKE_EXE_LINKER_FLAGS_INIT "-B${UMSKT_ARM64_SYSROOT}/lib -L${UMSKT_ARM64_SYSROOT}/lib")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-B${UMSKT_ARM64_SYSROOT}/lib -L${UMSKT_ARM64_SYSROOT}/lib")

# CTest and GoogleTest discovery run the test programs in qemu-aarch64.
set(CMAKE_CROSSCOMPILING_EMULATOR qemu-aarch64 -L ${UMSKT_ARM64_SYSROOT})

set(CMAKE_FIND_ROOT_PATH ${UMSKT_ARM64_SYSROOT})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
