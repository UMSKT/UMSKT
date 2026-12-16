# This file is a part of the UMSKT Project
#
# Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# GoogleTest unit tests for libumskt and the CLI. The parent CMakeLists.txt
# adds this folder when UMSKT_BUILD_TESTS is ON on a hosted target.

# FetchContent_MakeAvailable and gtest_discover_tests(DISCOVERY_MODE) need 3.18.
cmake_minimum_required(VERSION 3.18)

# GoogleTest: use an installed copy (1.14 or later) if CMake finds one, else
# download the release below. Set UMSKT_FETCH_GTEST=ON to always download.
option(UMSKT_FETCH_GTEST "Download GoogleTest even if an installed copy is found" OFF)
set(UMSKT_GTEST_VERSION 1.17.0)
if (NOT UMSKT_FETCH_GTEST)
    find_package(GTest 1.14 CONFIG QUIET)
endif()
if (GTest_FOUND)
    message(STATUS "[UMSKT] Using the installed GoogleTest ${GTest_VERSION}")
else()
    message(STATUS "[UMSKT] Downloading GoogleTest ${UMSKT_GTEST_VERSION}")
    include(FetchContent)
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/releases/download/v${UMSKT_GTEST_VERSION}/googletest-${UMSKT_GTEST_VERSION}.tar.gz
        URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    # Use the same C runtime as UMSKT with MSVC, and do not install GoogleTest.
    set(gtest_force_shared_crt OFF CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    # GoogleTest 1.17.0 builds with -WX under clang-cl. Clang 22 and later
    # warn about the char8_t to char32_t conversion in gtest-printers.h
    # (-Wcharacter-conversion), and the build stops. The conversion is
    # intended, so turn the warning off for GoogleTest and for the tests,
    # which include the same header.
    include(CheckCXXCompilerFlag)
    check_cxx_compiler_flag(-Wcharacter-conversion UMSKT_HAVE_WCHARACTER_CONVERSION)
    if (UMSKT_HAVE_WCHARACTER_CONVERSION)
        add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Wno-character-conversion>)
    endif()
    FetchContent_MakeAvailable(googletest)
endif()
include(GoogleTest)

# Unit tests of libumskt. They use the same objects as the CLI.
add_executable(umskt_tests
    test_mini_bn.cpp
    test_crypto.cpp
    test_pidgen2.cpp
    test_pidgen3.cpp
    test_confid.cpp
)
target_link_libraries(umskt_tests PRIVATE umskt_core GTest::gtest_main)
# test_confid.cpp runs two threads at the same time.
find_package(Threads REQUIRED)
target_link_libraries(umskt_tests PRIVATE Threads::Threads)
target_include_directories(umskt_tests PRIVATE "${CMAKE_SOURCE_DIR}/src")
gtest_discover_tests(umskt_tests DISCOVERY_TIMEOUT 60 DISCOVERY_MODE PRE_TEST)

# Unit tests of the CLI: option parsing, number parsing and the key output.
add_executable(umskt_cli_tests test_cli.cpp)
target_link_libraries(umskt_cli_tests PRIVATE umskt_cli_core umskt_core GTest::gtest_main)
target_include_directories(umskt_cli_tests PRIVATE "${CMAKE_SOURCE_DIR}/src")
gtest_discover_tests(umskt_cli_tests DISCOVERY_TIMEOUT 60 DISCOVERY_MODE PRE_TEST)

# The C interface: unit tests that link the built libumskt (static or
# shared), and a compile check of the header as strict C89.
if (UMSKT_HAVE_LIBRARY)
    add_executable(umskt_c_api_tests test_c_api.cpp)
    target_link_libraries(umskt_c_api_tests PRIVATE umskt::libumskt GTest::gtest_main)
    gtest_discover_tests(umskt_c_api_tests DISCOVERY_TIMEOUT 60 DISCOVERY_MODE PRE_TEST)

    add_library(umskt_c_header_check OBJECT c_header_check.c)
    target_link_libraries(umskt_c_header_check PRIVATE umskt::libumskt)
    set_target_properties(umskt_c_header_check PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
        target_compile_options(umskt_c_header_check PRIVATE -pedantic -Werror -Wall)
    endif()
    # Build the check with the tests.
    add_dependencies(umskt_c_api_tests umskt_c_header_check)
endif()
