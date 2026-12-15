# This file is a part of the UMSKT Project
#
# Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# Known-vector tests for libumskt. The parent CMakeLists.txt adds this
# folder when UMSKT_BUILD_TESTS is ON on a hosted target.

# One program holds all test cases. Each CTest entry runs the cases whose
# names start with the given prefix, so that a failure shows the area.
add_executable(umskt_tests
    test_main.cpp
    test_mini_bn.cpp
    test_crypto.cpp
    test_pidgen2.cpp
    test_pidgen3.cpp
    test_confid.cpp
)
# The tests use the same libumskt objects as the CLI.
target_link_libraries(umskt_tests PRIVATE umskt_core)
target_include_directories(umskt_tests PRIVATE "${CMAKE_SOURCE_DIR}/src")

foreach (UMSKT_TEST_GROUP MiniBN MiniEC MiniSHA1 Crypto PIDGEN2 PIDGEN3 BINK1998 BINK2002 ConfID)
    add_test(NAME ${UMSKT_TEST_GROUP} COMMAND umskt_tests ${UMSKT_TEST_GROUP})
endforeach()

# The C interface: a C99 program that includes include/umskt/umskt.h and
# links the built libumskt (static or shared). Only with UMSKT_BUILD_LIBRARY.
if (UMSKT_HAVE_LIBRARY)
    add_executable(umskt_c_api_test test_c_api.c)
    set_target_properties(umskt_c_api_test PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    target_link_libraries(umskt_c_api_test PRIVATE umskt::libumskt)
    add_test(NAME CAPI COMMAND umskt_c_api_test)
endif()
