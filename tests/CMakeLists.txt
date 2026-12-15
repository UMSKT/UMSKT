# This file is a part of the UMSKT Project
#
# Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# Known-vector tests for libumskt. The parent CMakeLists.txt adds this
# folder when UMSKT_BUILD_TESTS is ON on a hosted target.

# Compile the library sources one time and link them into each test program.
list(TRANSFORM UMSKT_LIB_SOURCES PREPEND "${CMAKE_SOURCE_DIR}/" OUTPUT_VARIABLE UMSKT_TEST_LIB_SOURCES)
add_library(umskt_testlib STATIC ${UMSKT_TEST_LIB_SOURCES})
target_include_directories(umskt_testlib PUBLIC "${CMAKE_SOURCE_DIR}/src")

# One program holds all test cases. Each CTest entry runs the cases whose
# names start with the given prefix, so that a failure shows the area.
add_executable(umskt_tests
    test_main.cpp
    test_mini_bn.cpp
    test_pidgen3.cpp
    test_confid.cpp
)
target_link_libraries(umskt_tests PRIVATE umskt_testlib)

foreach (UMSKT_TEST_GROUP MiniBN MiniEC MiniSHA1 PIDGEN3 BINK1998 BINK2002 ConfID)
    add_test(NAME ${UMSKT_TEST_GROUP} COMMAND umskt_tests ${UMSKT_TEST_GROUP})
endforeach()
