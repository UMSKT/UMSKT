/**
 * This file is a part of the UMSKT Project
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * @FileCreated 2026-12-14
 * @Maintainer Neo
 *
 * Known-vector tests for ConfirmationID::Generate.
 *
 * Source of the vectors:
 *  - The Windows installation ID is the CI test input in .github/workflows.
 *  - The Office 2007 installation ID and product ID are from issue #90.
 *  - The expected confirmation IDs are the output of master at 769a3df.
 *    They are regression vectors: they protect the current behavior.
 *    They were not checked against a Microsoft activation server.
 */

#include <gtest/gtest.h>

#include "libumskt/confid/confid.h"
#include "libumskt/confid/confid_math.h"
#include "test_vectors.h"

#include <string.h>
#include <thread>

/** Activation modes. The values are the same as ACTIVATION_ALGORITHM in cli.cpp. */
enum {
    MODE_WINDOWS = 0,
    MODE_OFFICE_XP = 1,
    MODE_OFFICE_2K3 = 2,
    MODE_OFFICE_2K7 = 3,
    MODE_PLUS_DME = 4,
    MODE_OFFICE_ACC = 5
};

static const char kWindowsIID[] = "253286028742154311079061239762245184619981623171292574";
static const char kOffice2k7IID[] = "065795-710280-096543-513302-537511-539171-299093-205161-559725";
static const char kOffice2k7PID[] = "81599-864-7510697-65628";

/**
 * Make the constants of a product family from its keys.json strings.
 *
 * @param act The decimal strings of the family.
 * @return The constants. The test fails if the strings are not accepted.
 */
static umskt::confid::ConfidParams load(const TestActivation &act) {
    umskt::confid::ConfidParams params{};
    EXPECT_TRUE(umskt::confid::ConfidParams::fromDecimal(act.p, act.x, act.priv, act.iidKey, params)) << act.name;
    return params;
}

/**
 * Find the keys.json strings of the product family that a mode uses.
 *
 * @param mode Activation mode.
 * @return The strings of the family, or NULL for an unknown mode.
 */
static const TestActivation *activationFor(int mode) {
    const char *name = ConfirmationID::activationName((ConfidMode)mode);
    const TestActivation *all[] = {&kActWindows, &kActOffice, &kActPlusDme};
    for (const TestActivation *act : all) {
        if (name && strcmp(name, act->name) == 0) {
            return act;
        }
    }
    return NULL;
}

/**
 * Run ConfirmationID::Generate and compare the result code and, on success,
 * the confirmation ID.
 *
 * @param iid      Installation ID.
 * @param mode     Activation mode.
 * @param pid      Product ID, or NULL if the mode does not use it.
 * @param override Non-zero to skip the installation ID version check.
 * @param wantRc   Expected result code.
 * @param wantCid  Expected confirmation ID, or NULL if wantRc is not SUCCESS.
 */
static void checkCid(const char *iid, int mode, const char *pid, int override, int wantRc, const char *wantCid) {
    char cid[49];
    memset(cid, 0, sizeof(cid));
    const TestActivation *act = activationFor(mode);
    ASSERT_NE(act, nullptr) << "mode " << mode;
    int rc = ConfirmationID::Generate(load(*act), iid, cid, (ConfidMode)mode, pid, override != 0);
    EXPECT_TRUE(rc == wantRc);
    if (wantCid) {
        EXPECT_STREQ(cid, wantCid);
    }
}

/**
 * Windows XP: known installation ID gives the known confirmation ID.
 */
TEST(ConfID, Windows) {
    checkCid(kWindowsIID, MODE_WINDOWS, NULL, 0, SUCCESS, "020052-539422-707952-510766-409626-387731-998883");
}

/**
 * Windows XP: dashes and spaces in the installation ID do not change the result.
 */
TEST(ConfID, WindowsSeparators) {
    checkCid("253286-028742-154311-079061-239762-245184-619981-623171-292574", MODE_WINDOWS, NULL, 0, SUCCESS,
             "020052-539422-707952-510766-409626-387731-998883");
    checkCid("253286 028742 154311 079061 239762 245184 619981 623171 292574", MODE_WINDOWS, NULL, 0, SUCCESS,
             "020052-539422-707952-510766-409626-387731-998883");
}

/**
 * Office 2007: installation ID and product ID from issue #90.
 */
TEST(ConfID, Office2007) {
    checkCid(kOffice2k7IID, MODE_OFFICE_2K7, kOffice2k7PID, 0, SUCCESS,
             "189866-882593-722032-581712-555710-274995-193676");
}

/**
 * Plus! Digital Media Edition: regression vector with the Windows installation ID.
 */
TEST(ConfID, PlusDME) {
    checkCid(kWindowsIID, MODE_PLUS_DME, NULL, 0, SUCCESS, "131333-429762-702750-495021-755140-450354-208532");
}

/**
 * Office XP with the version check off: regression vector with the Windows installation ID.
 */
TEST(ConfID, OfficeXPOverride) {
    checkCid(kWindowsIID, MODE_OFFICE_XP, NULL, 1, SUCCESS, "159572-650301-940372-363832-868653-657291-093252");
}

/**
 * A Windows installation ID is not a valid Office XP or Office Accounting
 * installation ID when the version check is on.
 */
TEST(ConfID, UnknownVersion) {
    checkCid(kWindowsIID, MODE_OFFICE_XP, NULL, 0, ERR_UNKNOWN_VERSION, NULL);
    checkCid(kOffice2k7IID, MODE_WINDOWS, NULL, 0, ERR_UNKNOWN_VERSION, NULL);
}

/**
 * Incorrect installation IDs give the applicable error code.
 */
TEST(ConfID, InputErrors) {
    checkCid("253286028742154311079061239762245184619981623171292575", MODE_WINDOWS, NULL, 0,
             ERR_INVALID_CHECK_DIGIT, NULL);
    checkCid("2532860287421543110790612397622451846199816231712925x4", MODE_WINDOWS, NULL, 0,
             ERR_INVALID_CHARACTER, NULL);
    checkCid("253286028742", MODE_WINDOWS, NULL, 0, ERR_TOO_SHORT, NULL);
}

/**
 * The field arithmetic obeys the field laws for each product family:
 * inverse, square root, and distribution of multiplication over addition.
 */
TEST(ConfID, ResidueFieldLaws) {
    using namespace umskt::confid;
    const ConfidParams loaded[] = {load(kActWindows), load(kActOffice), load(kActPlusDme)};
    for (const ConfidParams &family : loaded) {
        const ConfidParams *params = &family;
        Field F(*params);
        Residue a(F, 0x123456789ABCDull % F.mod()), b(F, 0xFEDCBA987654ull % F.mod()), c(F, 42);
        EXPECT_TRUE((a * a.inverse()).value() == 1);
        EXPECT_TRUE(a * (b + c) == a * b + a * c);
        EXPECT_TRUE((a - a).value() == 0);
        EXPECT_TRUE((a + (-a)).value() == 0);
        Residue sq = b * b, root(F, 0);
        ASSERT_TRUE(sq.sqrt(root));
        EXPECT_TRUE(root * root == sq);
        Residue nr(F, params->nonResidue);
        EXPECT_FALSE(nr.sqrt(root));
        EXPECT_TRUE(a.pow(F.mod() - 1).value() == 1); // Fermat
    }
}

/**
 * The binary inverse of the 16-bit build gives the same result as the
 * division form of the other builds.
 */
TEST(ConfID, BinaryInverseAgrees) {
    using namespace umskt::confid;
    const ConfidParams loaded[] = {load(kActWindows), load(kActOffice), load(kActPlusDme)};
    for (const ConfidParams &family : loaded) {
        Field F(family);
        u64 x = 0x9E3779B97F4A7C15ull % F.mod();
        for (int i = 0; i < 2000; i++) {
            x = F.mul(x, 0x5851F42D4C957F2Dull % F.mod()) + 1;
            if (x >= F.mod()) {
                x -= F.mod();
            }
            ASSERT_EQ(F.invBinary(x), F.inv(x)) << "iteration " << i;
        }
        EXPECT_EQ(F.invBinary(1), 1u);
        EXPECT_EQ(F.mul(F.invBinary(F.mod() - 1), F.mod() - 1), 1u);
    }
}

/**
 * Generate has no shared state: two threads with different product families
 * at the same time both get their known confirmation IDs.
 */
TEST(ConfID, ConcurrentModes) {
    const umskt::confid::ConfidParams windows = load(kActWindows), plus = load(kActPlusDme);
    bool okWindows = true, okPlus = true;
    std::thread t1([&] {
        for (int i = 0; i < 20; i++) {
            char cid[49];
            int rc = ConfirmationID::Generate(windows, kWindowsIID, cid, ConfidMode::Windows, NULL, false);
            okWindows = okWindows && rc == SUCCESS && strcmp(cid, "020052-539422-707952-510766-409626-387731-998883") == 0;
        }
    });
    std::thread t2([&] {
        for (int i = 0; i < 20; i++) {
            char cid[49];
            int rc = ConfirmationID::Generate(plus, kWindowsIID, cid, ConfidMode::PlusDME, NULL, false);
            okPlus = okPlus && rc == SUCCESS && strcmp(cid, "131333-429762-702750-495021-755140-450354-208532") == 0;
        }
    });
    t1.join();
    t2.join();
    EXPECT_TRUE(okWindows);
    EXPECT_TRUE(okPlus);
}

/**
 * The C interface refuses a mode outside 0 to 5.
 */
TEST(ConfID, InvalidMode) {
    EXPECT_FALSE(ConfirmationID::isValidMode(-1));
    EXPECT_FALSE(ConfirmationID::isValidMode(6));
    EXPECT_TRUE(ConfirmationID::isValidMode(5));
}

/**
 * The constants that fromDecimal makes from the keys.json strings are the
 * same as the constants that were in confid_math.cpp before they moved to
 * keys.json.
 */
TEST(ConfIDParams, FromDecimalMatchesFormerConstants) {
    using umskt::confid::ConfidParams;
    struct Expected {
        const TestActivation *act;
        u64 mod, nonResidue, f[6], recipLo, recipHi, mulLo, mulHi;
        u8 iidKey[4];
    };
    const Expected expected[] = {
        {&kActWindows, 0x16A6B036D7F2A79, 43,
         {0x0, 0x21840136C85381, 0x44197B83892AD0, 0x1400606322B3B04, 0x1400606322B3B04, 0x1},
         0x604FA6A1C6346A87, 0x2D351C6D04F8B, 0x04E21B9D10F127C1, 0x40DA7C36D44C, {0x6A, 0xC8, 0x5E, 0xD4}},
        {&kActOffice, 0x16E48DD18451FE9, 3,
         {0x0, 0xE5F5ECD95C8FD2, 0xFF28276F11F61, 0xFB2BD9132627E6, 0xE5F5ECD95C8FD2, 0x1},
         0x4FA8E4A40CDAE44A, 0x2CBAF12A59BBE, 0xEFE0302A1F7A5341, 0x01FB8CF48A70DF, {0x5A, 0x30, 0xB9, 0xF3}},
        {&kActPlusDme, 0x16A5DABA0605983, 2,
         {0x334F24F75CAA0E, 0x1392FF62889BD7B, 0x135131863BA2DB8, 0x153208E78006010, 0x163694F26056DB, 0x1},
         0x2C5C4D3654A594F0, 0x2D36C691A4EA5, 0x7C4254C43A5D1181, 0x01C61212ECE610, {0x6A, 0xC8, 0x5E, 0xD4}},
    };
    for (const Expected &e : expected) {
        ConfidParams got = load(*e.act);
        EXPECT_EQ(got.mod, e.mod) << e.act->name;
        EXPECT_EQ(got.nonResidue, e.nonResidue) << e.act->name;
        for (int i = 0; i < 6; i++) {
            EXPECT_EQ(got.f[i], e.f[i]) << e.act->name << " f[" << i << "]";
        }
        EXPECT_EQ(got.recipLo, e.recipLo) << e.act->name;
        EXPECT_EQ(got.recipHi, e.recipHi) << e.act->name;
        EXPECT_EQ(got.mulLo, e.mulLo) << e.act->name;
        EXPECT_EQ(got.mulHi, e.mulHi) << e.act->name;
        EXPECT_EQ(memcmp(got.iidKey, e.iidKey, 4), 0) << e.act->name;
    }
}

/**
 * fromDecimal refuses values that the field arithmetic cannot use.
 */
TEST(ConfIDParams, FromDecimalRefusesBadInput) {
    using umskt::confid::ConfidParams;
    ConfidParams out{};
    const TestActivation &w = kActWindows;
    // p is even, too small, too large, or not a number.
    EXPECT_FALSE(ConfidParams::fromDecimal("102011604035381882", w.x, w.priv, w.iidKey, out));
    EXPECT_FALSE(ConfidParams::fromDecimal("65537", w.x, w.priv, w.iidKey, out));
    EXPECT_FALSE(ConfidParams::fromDecimal("288230376151711813", w.x, w.priv, w.iidKey, out));
    EXPECT_FALSE(ConfidParams::fromDecimal("1020116040353818x1", w.x, w.priv, w.iidKey, out));
    EXPECT_FALSE(ConfidParams::fromDecimal(NULL, w.x, w.priv, w.iidKey, out));
    // The polynomial is not monic, or a coefficient is not less than p.
    const char *notMonic[6] = {w.x[0], w.x[1], w.x[2], w.x[3], w.x[4], "2"};
    EXPECT_FALSE(ConfidParams::fromDecimal(w.p, notMonic, w.priv, w.iidKey, out));
    const char *tooLarge[6] = {w.p, w.x[1], w.x[2], w.x[3], w.x[4], w.x[5]};
    EXPECT_FALSE(ConfidParams::fromDecimal(w.p, tooLarge, w.priv, w.iidKey, out));
    // The multiplier is 2^128 or more, and the key is 2^32 or more.
    EXPECT_FALSE(ConfidParams::fromDecimal(w.p, w.x, "340282366920938463463374607431768211456", w.iidKey, out));
    EXPECT_FALSE(ConfidParams::fromDecimal(w.p, w.x, w.priv, "4294967296", out));
    // The valid strings are accepted.
    EXPECT_TRUE(ConfidParams::fromDecimal(w.p, w.x, w.priv, w.iidKey, out));
}
