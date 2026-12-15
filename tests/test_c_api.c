/*
 * This file is a part of the UMSKT Project
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Test of the C interface of libumskt (include/umskt/umskt.h). This file is
 * C99, not C++: it shows that a C program can include the header and link
 * the library. It links the built libumskt (static or shared), not the
 * object files.
 */

#include <umskt/umskt.h>

#include <stdio.h>
#include <string.h>

#include "test_vectors.h"

/** Number of failed checks. */
static int failures = 0;

/** Number of checks. */
static int checks = 0;

/**
 * Count a check and show it if it fails.
 *
 * @param ok Result of the check.
 * @param text The checked expression.
 * @param line Source line of the check.
 */
static void check(int ok, const char *text, int line) {
    checks++;
    if (!ok) {
        failures++;
        printf("  FAIL test_c_api.c:%d: %s\n", line, text);
    }
}

#define CHECK(x) check((x) != 0, #x, __LINE__)

/**
 * Load the curve of a test BINK through the C interface.
 *
 * @param c Curve parameters.
 * @param withPrivateKey Non-zero to load the order and the private key.
 * @return The curve, or NULL.
 */
static PIDGEN3_Curve *load(const TestCurve *c, int withPrivateKey) {
    return PIDGEN3_Curve_new(c->p, c->a, c->b, c->gx, c->gy, c->kx, c->ky,
                             withPrivateKey ? c->n : NULL, withPrivateKey ? c->priv : NULL);
}

/**
 * Validate known keys, generate and validate new keys (PIDGEN3 and PIDGEN2),
 * and make a known confirmation ID, through the C interface.
 *
 * @return 0 if all checks pass, else 1.
 */
int main(void) {
    char key[UMSKT_PK_BUFFER_SIZE];
    char cid[UMSKT_CONFID_BUFFER_SIZE];
    char p2key[UMSKT_PIDGEN2_BUFFER_SIZE];
    PIDGEN2_KeyInfo p2info;
    uint32_t serial = 0;
    PIDGEN3_Curve *c2e, *c54, *verifyOnly;
    int i;

    CHECK(UMSKT_GetApiVersion() == UMSKT_API_VERSION);

    c2e = load(&kBink2E, 1);
    c54 = load(&kBink54, 1);
    verifyOnly = load(&kBink2E, 0);
    CHECK(c2e != NULL && c54 != NULL && verifyOnly != NULL);
    CHECK(PIDGEN3_Curve_canGenerate(c2e) == 1);
    CHECK(PIDGEN3_Curve_canGenerate(verifyOnly) == 0);

    /* A point that is not on the curve gives NULL. */
    CHECK(PIDGEN3_Curve_new(kBink2E.p, kBink2E.a, kBink2E.b, kBink2E.gx, kBink2E.gy,
                            kBink2E.kx, kBink2E.gy, NULL, NULL) == NULL);

    /* Known keys. */
    CHECK(PIDGEN3_BINK1998_Verify(c2e, "7KWK79W7H4T64D6DB8V7BW7MW") == 1);
    CHECK(PIDGEN3_BINK1998_Verify(verifyOnly, "7KWK79W7H4T64D6DB8V7BW7MW") == 1);
    CHECK(PIDGEN3_BINK1998_Verify(c2e, "7KWK79W7H4T64D6DB8V7BW7MB") == 0);
    CHECK(PIDGEN3_BINK2002_Verify(c54, &serial, "QX7C76668GRHTTC9XXD64QKVM") == 1);
    CHECK(PIDGEN3_BINK2002_Verify(c54, NULL, "QX7C76668GRHTTC9XXD64QKV7") == 0);

    /* Generated keys. */
    for (i = 0; i < 4; i++) {
        memset(key, 0, sizeof(key));
        CHECK(PIDGEN3_BINK1998_Generate(c2e, 640000000u + (uint32_t)i, i & 1, key) == 1);
        CHECK(strlen(key) == UMSKT_PK_LENGTH);
        CHECK(PIDGEN3_BINK1998_Verify(c2e, key) == 1);

        memset(key, 0, sizeof(key));
        CHECK(PIDGEN3_BINK2002_Generate(c54, 640, (uint32_t)i * 7u, i & 1, 0, 999999, key) == 1);
        CHECK(PIDGEN3_BINK2002_Verify(c54, &serial, key) == 1);
        CHECK(serial <= 999999u);
    }

    /* A curve without a private key cannot generate. */
    CHECK(PIDGEN3_BINK1998_Generate(verifyOnly, 640000000u, 0, key) == 0);
    CHECK(PIDGEN3_BINK1998_Verify(NULL, "7KWK79W7H4T64D6DB8V7BW7MW") == 0);

    /* Confirmation IDs. */
    CHECK(ConfirmationID_Generate("253286028742154311079061239762245184619981623171292574", cid,
                                  UMSKT_CONFID_MODE_WINDOWS, NULL, 0) == UMSKT_CONFID_SUCCESS);
    CHECK(strcmp(cid, "020052-539422-707952-510766-409626-387731-998883") == 0);
    CHECK(ConfirmationID_Generate("12345", cid, UMSKT_CONFID_MODE_WINDOWS, NULL, 0) == UMSKT_CONFID_ERR_TOO_SHORT);

    /* PIDGEN2 keys. */
    CHECK(PIDGEN2_Verify("111-1111111", NULL) == UMSKT_PIDGEN2_RETAIL);
    CHECK(PIDGEN2_Verify("0956-1111111", NULL) == UMSKT_PIDGEN2_OFFICE);
    CHECK(PIDGEN2_Verify("06099-OEM-0009516-11111", &p2info) == UMSKT_PIDGEN2_OEM);
    CHECK(p2info.day == 60 && p2info.year == 99 && p2info.serial == 951 && p2info.oemTail == 11111);
    CHECK(PIDGEN2_Verify("333-1111111", NULL) == UMSKT_PIDGEN2_INVALID);
    CHECK(PIDGEN2_Verify(NULL, NULL) == UMSKT_PIDGEN2_INVALID);
    memset(&p2info, 0, sizeof(p2info));
    p2info.type = UMSKT_PIDGEN2_RETAIL;
    p2info.site = 95;
    p2info.serial = 111111;
    CHECK(PIDGEN2_Generate(&p2info, p2key) == 1);
    CHECK(strcmp(p2key, "095-1111111") == 0);
    p2info.type = UMSKT_PIDGEN2_OEM;
    p2info.day = 60;
    p2info.year = 99;
    p2info.serial = 951;
    p2info.oemTail = 11111;
    CHECK(PIDGEN2_Generate(&p2info, p2key) == 1);
    CHECK(strcmp(p2key, "06099-OEM-0009516-11111") == 0);
    p2info.year = 3;
    CHECK(PIDGEN2_Generate(&p2info, p2key) == 0);
    p2info.type = 9;
    CHECK(PIDGEN2_Generate(&p2info, p2key) == 0);
    CHECK(PIDGEN2_Generate(NULL, p2key) == 0);

    PIDGEN3_Curve_free(c2e);
    PIDGEN3_Curve_free(c54);
    PIDGEN3_Curve_free(verifyOnly);
    PIDGEN3_Curve_free(NULL);

    printf("C interface: %d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
