/*
 * This file is a part of the UMSKT Project
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Unit tests of the C interface of libumskt (include/umskt/umskt.h). The
 * tests link the built libumskt (static or shared), not the object files.
 * c_header_check.c makes sure that the header also compiles as C89.
 */

#include <umskt/umskt.h>

#include <gtest/gtest.h>
#include <string.h>

#include "test_vectors.h"

/**
 * Load the curve of a test BINK through the C interface.
 *
 * @param c Curve parameters.
 * @param withPrivateKey true to load the order and the private key.
 * @return The curve, or NULL.
 */
static PIDGEN3_Curve *load(const TestCurve &c, bool withPrivateKey) {
    return PIDGEN3_Curve_new(c.p, c.a, c.b, c.gx, c.gy, c.kx, c.ky, withPrivateKey ? c.n : NULL,
                             withPrivateKey ? c.priv : NULL);
}

/**
 * Test fixture: the curves of BINK 2E and BINK 54, with and without the private key.
 */
class CAPI : public testing::Test {
protected:
    PIDGEN3_Curve *c2e = nullptr;
    PIDGEN3_Curve *c54 = nullptr;
    PIDGEN3_Curve *verifyOnly = nullptr;

    /**
     * Load the curves before each test.
     */
    void SetUp() override {
        c2e = load(kBink2E, true);
        c54 = load(kBink54, true);
        verifyOnly = load(kBink2E, false);
        ASSERT_NE(c2e, nullptr);
        ASSERT_NE(c54, nullptr);
        ASSERT_NE(verifyOnly, nullptr);
    }

    /**
     * Free the curves after each test.
     */
    void TearDown() override {
        PIDGEN3_Curve_free(c2e);
        PIDGEN3_Curve_free(c54);
        PIDGEN3_Curve_free(verifyOnly);
    }
};

/**
 * The library and the header have the same interface version.
 */
TEST(CAPIVersion, MatchesHeader) {
    EXPECT_EQ(UMSKT_GetApiVersion(), UMSKT_API_VERSION);
    ASSERT_NE(UMSKT_GetVersionString(), nullptr);
    EXPECT_STREQ(UMSKT_GetVersionString(), UMSKT_VERSION_STRING);
}

/**
 * A curve can generate keys only when it has the order and the private key.
 * A point that is not on the curve gives NULL. Free accepts NULL.
 */
TEST_F(CAPI, CurveLoading) {
    EXPECT_EQ(PIDGEN3_Curve_canGenerate(c2e), 1);
    EXPECT_EQ(PIDGEN3_Curve_canGenerate(verifyOnly), 0);
    EXPECT_EQ(PIDGEN3_Curve_new(kBink2E.p, kBink2E.a, kBink2E.b, kBink2E.gx, kBink2E.gy, kBink2E.kx, kBink2E.gy,
                                NULL, NULL),
              nullptr);
    PIDGEN3_Curve_free(NULL);
}

/**
 * Known BINK1998 and BINK2002 keys are valid; changed keys are not valid.
 */
TEST_F(CAPI, KnownKeys) {
    uint32_t serial = 0;
    EXPECT_EQ(PIDGEN3_BINK1998_Verify(c2e, "7KWK79W7H4T64D6DB8V7BW7MW"), 1);
    EXPECT_EQ(PIDGEN3_BINK1998_Verify(verifyOnly, "7KWK79W7H4T64D6DB8V7BW7MW"), 1);
    EXPECT_EQ(PIDGEN3_BINK1998_Verify(c2e, "7KWK79W7H4T64D6DB8V7BW7MB"), 0);
    EXPECT_EQ(PIDGEN3_BINK1998_Verify(NULL, "7KWK79W7H4T64D6DB8V7BW7MW"), 0);
    EXPECT_EQ(PIDGEN3_BINK2002_Verify(c54, &serial, "QX7C76668GRHTTC9XXD64QKVM"), 1);
    EXPECT_EQ(PIDGEN3_BINK2002_Verify(c54, NULL, "QX7C76668GRHTTC9XXD64QKV7"), 0);
}

/**
 * Generated BINK1998 and BINK2002 keys are valid. A curve without a private
 * key cannot generate.
 */
TEST_F(CAPI, GenerateThenVerify) {
    char key[UMSKT_PK_BUFFER_SIZE];
    uint32_t serial = 0;
    for (uint32_t i = 0; i < 4; i++) {
        memset(key, 0, sizeof(key));
        ASSERT_EQ(PIDGEN3_BINK1998_Generate(c2e, 640000000u + i, (int)(i & 1), key), 1);
        EXPECT_EQ(strlen(key), (size_t)UMSKT_PK_LENGTH);
        EXPECT_EQ(PIDGEN3_BINK1998_Verify(c2e, key), 1);

        memset(key, 0, sizeof(key));
        ASSERT_EQ(PIDGEN3_BINK2002_Generate(c54, 640, i * 7u, (int)(i & 1), 0, 999999, key), 1);
        EXPECT_EQ(PIDGEN3_BINK2002_Verify(c54, &serial, key), 1);
        EXPECT_LE(serial, 999999u);
    }
    EXPECT_EQ(PIDGEN3_BINK1998_Generate(verifyOnly, 640000000u, 0, key), 0);
}

/**
 * PIDGEN2 keys: known keys, their fields, and generation with fields out of range.
 */
TEST(CAPIPidgen2, VerifyAndGenerate) {
    char key[UMSKT_PIDGEN2_BUFFER_SIZE];
    PIDGEN2_KeyInfo info;
    EXPECT_EQ(PIDGEN2_Verify("111-1111111", NULL), UMSKT_PIDGEN2_RETAIL);
    EXPECT_EQ(PIDGEN2_Verify("0956-1111111", NULL), UMSKT_PIDGEN2_OFFICE);
    ASSERT_EQ(PIDGEN2_Verify("06099-OEM-0009516-11111", &info), UMSKT_PIDGEN2_OEM);
    EXPECT_EQ(info.day, 60u);
    EXPECT_EQ(info.year, 99u);
    EXPECT_EQ(info.serial, 951u);
    EXPECT_EQ(info.oemTail, 11111u);
    EXPECT_EQ(PIDGEN2_Verify("333-1111111", NULL), UMSKT_PIDGEN2_INVALID);
    EXPECT_EQ(PIDGEN2_Verify(NULL, NULL), UMSKT_PIDGEN2_INVALID);

    memset(&info, 0, sizeof(info));
    info.type = UMSKT_PIDGEN2_RETAIL;
    info.site = 95;
    info.serial = 111111;
    ASSERT_EQ(PIDGEN2_Generate(&info, key), 1);
    EXPECT_STREQ(key, "095-1111111");

    info.type = UMSKT_PIDGEN2_OEM;
    info.day = 60;
    info.year = 99;
    info.serial = 951;
    info.oemTail = 11111;
    ASSERT_EQ(PIDGEN2_Generate(&info, key), 1);
    EXPECT_STREQ(key, "06099-OEM-0009516-11111");

    info.year = 3;
    EXPECT_EQ(PIDGEN2_Generate(&info, key), 0);
    info.type = 9;
    EXPECT_EQ(PIDGEN2_Generate(&info, key), 0);
    EXPECT_EQ(PIDGEN2_Generate(NULL, key), 0);
}

/**
 * Confirmation IDs: a known installation ID and a too short one, with the
 * constants loaded from the keys.json strings.
 */
TEST(CAPIConfirmationID, Generate) {
    ASSERT_STREQ(ConfirmationID_ActivationName(UMSKT_CONFID_MODE_WINDOWS), kActWindows.name);
    ConfirmationID_Params *params =
        ConfirmationID_Params_new(kActWindows.p, kActWindows.x, kActWindows.priv, kActWindows.iidKey);
    ASSERT_NE(params, nullptr);
    char cid[UMSKT_CONFID_BUFFER_SIZE];
    ASSERT_EQ(ConfirmationID_Generate(params, "253286028742154311079061239762245184619981623171292574", cid,
                                      UMSKT_CONFID_MODE_WINDOWS, NULL, 0),
              UMSKT_CONFID_SUCCESS);
    EXPECT_STREQ(cid, "020052-539422-707952-510766-409626-387731-998883");
    EXPECT_EQ(ConfirmationID_Generate(params, "12345", cid, UMSKT_CONFID_MODE_WINDOWS, NULL, 0),
              UMSKT_CONFID_ERR_TOO_SHORT);
    ConfirmationID_Params_free(params);
}

/**
 * Each mode names its keys.json entry. Unknown modes, bad strings and NULL
 * constants are refused.
 */
TEST(CAPIConfirmationID, ParamsAndNames) {
    EXPECT_STREQ(ConfirmationID_ActivationName(UMSKT_CONFID_MODE_OFFICE_XP), kActOffice.name);
    EXPECT_STREQ(ConfirmationID_ActivationName(UMSKT_CONFID_MODE_OFFICE_2K3), kActOffice.name);
    EXPECT_STREQ(ConfirmationID_ActivationName(UMSKT_CONFID_MODE_OFFICE_2K7), kActOffice.name);
    EXPECT_STREQ(ConfirmationID_ActivationName(UMSKT_CONFID_MODE_PLUS_DME), kActPlusDme.name);
    EXPECT_STREQ(ConfirmationID_ActivationName(UMSKT_CONFID_MODE_OFFICE_ACC), kActPlusDme.name);
    EXPECT_EQ(ConfirmationID_ActivationName(6), nullptr);
    EXPECT_EQ(ConfirmationID_ActivationName(-1), nullptr);

    EXPECT_EQ(ConfirmationID_Params_new("4", kActWindows.x, kActWindows.priv, kActWindows.iidKey), nullptr);
    EXPECT_EQ(ConfirmationID_Params_new(kActWindows.p, NULL, kActWindows.priv, kActWindows.iidKey), nullptr);
    ConfirmationID_Params_free(NULL);

    char cid[UMSKT_CONFID_BUFFER_SIZE];
    EXPECT_EQ(ConfirmationID_Generate(NULL, "253286028742154311079061239762245184619981623171292574", cid,
                                      UMSKT_CONFID_MODE_WINDOWS, NULL, 0),
              UMSKT_CONFID_ERR_UNKNOWN_VERSION);
}
