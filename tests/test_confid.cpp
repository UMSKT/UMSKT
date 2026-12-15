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
    int rc = ConfirmationID::Generate(iid, cid, (ConfidMode)mode, pid, override != 0);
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
    const ConfidParams *families[] = {&kWindowsParams, &kOfficeParams, &kPlusDmeParams};
    for (const ConfidParams *params : families) {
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
 * Generate has no shared state: two threads with different product families
 * at the same time both get their known confirmation IDs.
 */
TEST(ConfID, ConcurrentModes) {
    bool okWindows = true, okPlus = true;
    std::thread t1([&] {
        for (int i = 0; i < 20; i++) {
            char cid[49];
            int rc = ConfirmationID::Generate(kWindowsIID, cid, ConfidMode::Windows, NULL, false);
            okWindows = okWindows && rc == SUCCESS && strcmp(cid, "020052-539422-707952-510766-409626-387731-998883") == 0;
        }
    });
    std::thread t2([&] {
        for (int i = 0; i < 20; i++) {
            char cid[49];
            int rc = ConfirmationID::Generate(kWindowsIID, cid, ConfidMode::PlusDME, NULL, false);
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
