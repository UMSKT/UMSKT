/**
 * This file is a part of the UMSKT Project
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * @FileCreated 2026-12-14
 * @Maintainer Neo
 *
 * Minimal test harness for the libumskt known-vector tests.
 * The harness does not use the STL, exceptions or a third-party framework,
 * so that the tests build with the same constraints as libumskt.
 */

#ifndef UMSKT_TEST_H
#define UMSKT_TEST_H

#include <stdio.h>
#include <string.h>

/**
 * Signature of one test case. A test case records failures with the
 * UT_EXPECT macros and does not return a value.
 */
typedef void (*UmsktTestFn)(void);

/**
 * One entry in the global list of test cases.
 */
struct UmsktTestCase {
    const char *name;
    UmsktTestFn fn;
    UmsktTestCase *next;
};

/**
 * Add a test case to the global list. The UT_TEST macro calls this function
 * from a static object before main() starts.
 *
 * @param tc Test case to add. The object must stay valid until the program stops.
 */
void umskt_test_register(UmsktTestCase *tc);

/**
 * Record the result of one check.
 *
 * @param ok   Non-zero if the check passed.
 * @param expr Text of the checked expression.
 * @param file Source file of the check.
 * @param line Source line of the check.
 */
void umskt_test_check(int ok, const char *expr, const char *file, int line);

/**
 * Record a failed string comparison and show the two values.
 *
 * @param got      Value that the code under test returned.
 * @param expected Value that the test expected.
 * @param file     Source file of the check.
 * @param line     Source line of the check.
 */
void umskt_test_streq(const char *got, const char *expected, const char *file, int line);

/**
 * Registration helper. A static instance of this class adds one test case
 * to the global list when the program starts.
 */
struct UmsktTestRegistrar {
    UmsktTestCase tc;

    /**
     * Add the named test case to the global list.
     *
     * @param name Name of the test case, shown in the output.
     * @param fn   Function that runs the test case.
     */
    UmsktTestRegistrar(const char *name, UmsktTestFn fn) {
        tc.name = name;
        tc.fn = fn;
        tc.next = 0;
        umskt_test_register(&tc);
    }
};

/** Define and register a test case with the name NAME. */
#define UT_TEST(NAME)                                                     \
    static void ut_fn_##NAME(void);                                       \
    static UmsktTestRegistrar ut_reg_##NAME(#NAME, ut_fn_##NAME);          \
    static void ut_fn_##NAME(void)

/** Check that EXPR is true. The test case continues after a failure. */
#define UT_EXPECT(EXPR) umskt_test_check(!!(EXPR), #EXPR, __FILE__, __LINE__)

/** Check that two C strings are equal. The test case continues after a failure. */
#define UT_EXPECT_STREQ(GOT, EXPECTED) umskt_test_streq((GOT), (EXPECTED), __FILE__, __LINE__)

#endif // UMSKT_TEST_H
