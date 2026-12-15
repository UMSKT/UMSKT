/**
 * This file is a part of the UMSKT Project
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * @FileCreated 2026-12-14
 * @Maintainer Neo
 *
 * Test runner for the libumskt known-vector tests.
 */

#include "umskt_test.h"

static UmsktTestCase *g_first = 0;
static UmsktTestCase *g_last = 0;
static int g_failures = 0;
static int g_checks = 0;

/**
 * Add a test case to the end of the global list, so that the tests run in
 * the order of their definition in each file.
 *
 * @param tc Test case to add.
 */
void umskt_test_register(UmsktTestCase *tc) {
    if (g_last) {
        g_last->next = tc;
    } else {
        g_first = tc;
    }
    g_last = tc;
}

/**
 * Count one check and show a message if the check failed.
 *
 * @param ok   Non-zero if the check passed.
 * @param expr Text of the checked expression.
 * @param file Source file of the check.
 * @param line Source line of the check.
 */
void umskt_test_check(int ok, const char *expr, const char *file, int line) {
    g_checks++;
    if (!ok) {
        g_failures++;
        fprintf(stderr, "  FAIL %s:%d: %s\n", file, line, expr);
    }
}

/**
 * Compare two C strings, count one check and show both values if they
 * are not equal. A null pointer is not equal to any string.
 *
 * @param got      Value that the code under test returned.
 * @param expected Value that the test expected.
 * @param file     Source file of the check.
 * @param line     Source line of the check.
 */
void umskt_test_streq(const char *got, const char *expected, const char *file, int line) {
    int ok = got && expected && strcmp(got, expected) == 0;
    g_checks++;
    if (!ok) {
        g_failures++;
        fprintf(stderr, "  FAIL %s:%d: got \"%s\", expected \"%s\"\n", file, line,
                got ? got : "(null)", expected ? expected : "(null)");
    }
}

/**
 * Run all registered test cases, or only the test cases whose names start
 * with the first command-line argument.
 *
 * @param argc Number of command-line arguments.
 * @param argv Command-line arguments. argv[1] is an optional name prefix.
 * @return 0 if all checks passed, 1 if one or more checks failed.
 */
int main(int argc, char **argv) {
    const char *filter = argc > 1 ? argv[1] : 0;
    int run = 0;
    int failedCases = 0;

    for (UmsktTestCase *tc = g_first; tc; tc = tc->next) {
        if (filter && strncmp(tc->name, filter, strlen(filter)) != 0) {
            continue;
        }
        int before = g_failures;
        tc->fn();
        run++;
        if (g_failures != before) {
            failedCases++;
            printf("[FAIL] %s\n", tc->name);
        } else {
            printf("[ OK ] %s\n", tc->name);
        }
    }

    printf("%d test cases, %d checks, %d failed checks\n", run, g_checks, g_failures);
    if (run == 0) {
        fprintf(stderr, "No test case matches the filter.\n");
        return 1;
    }
    return failedCases ? 1 : 0;
}
