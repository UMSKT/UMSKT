/**
 * This file is a part of the UMSKT Project
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * @FileCreated 2026-12-14
 * @Maintainer Neo
 *
 * Tests for PIDGEN2 (Windows 95, Windows NT 4.0, Office 97 keys).
 *
 * Source of the vectors:
 *  - 095-1111111, 0956-1111111 and 06099-OEM-0009516-11111 are from the
 *    PIDGEN2 unit tests on the neo-refactor branch.
 *  - 111-1111111 is the well-known Windows 95 retail key.
 *  - The other keys are made by hand from the rules in PIDGEN2.h.
 */

#include <gtest/gtest.h>

#include "libumskt/pidgen2/PIDGEN2.h"

/**
 * Validate a key and compare the result type.
 *
 * @param key Key to validate.
 * @param want Expected result type.
 */
static void checkValidate(const char *key, PIDGEN2::KeyType want) {
    EXPECT_TRUE(PIDGEN2::Validate(key, NULL) == want);
}

/**
 * Generate a key from fields and compare the text.
 *
 * @param info Fields of the key.
 * @param want Expected key, or NULL if Generate must fail.
 */
static void checkGenerate(const PIDGEN2::KeyInfo &info, const char *want) {
    char key[PIDGEN2::KEY_BUFFER_SIZE];
    bool ok = PIDGEN2::Generate(info, key);
    if (want) {
        EXPECT_TRUE(ok);
        EXPECT_STREQ(key, want);
    } else {
        EXPECT_TRUE(!ok);
    }
}

/**
 * Mod 7 check digit: the digit sum with the check digit is a multiple of 7,
 * and the check digit is 1 to 7.
 */
TEST(PIDGEN2, Mod7) {
    EXPECT_TRUE(PIDGEN2::Mod7CheckDigit(111111) == 1);
    EXPECT_TRUE(PIDGEN2::Mod7CheckDigit(0) == 7);
    EXPECT_TRUE(PIDGEN2::Mod7CheckDigit(5) == 2);
    EXPECT_TRUE(PIDGEN2::isValidMod7(1111111));
    EXPECT_TRUE(PIDGEN2::isValidMod7(7));
    EXPECT_TRUE(!PIDGEN2::isValidMod7(0));        // sum 0, but the last digit is 0
    EXPECT_TRUE(!PIDGEN2::isValidMod7(1111118));  // last digit 8
    EXPECT_TRUE(!PIDGEN2::isValidMod7(1111112));  // sum 8
    for (DWORD body = 0; body < 1000000; body += 997) {
        EXPECT_TRUE(PIDGEN2::isValidMod7(body * 10 + PIDGEN2::Mod7CheckDigit(body)));
    }
}

/**
 * Site IDs: 333, 444, 555, 666, 777, 888 and 999 are not permitted.
 */
TEST(PIDGEN2, Site) {
    EXPECT_TRUE(PIDGEN2::isValidSite(0));
    EXPECT_TRUE(PIDGEN2::isValidSite(111));
    EXPECT_TRUE(PIDGEN2::isValidSite(222));
    EXPECT_TRUE(PIDGEN2::isValidSite(640));
    EXPECT_TRUE(PIDGEN2::isValidSite(998));
    EXPECT_TRUE(!PIDGEN2::isValidSite(333));
    EXPECT_TRUE(!PIDGEN2::isValidSite(888));
    EXPECT_TRUE(!PIDGEN2::isValidSite(999));
    EXPECT_TRUE(!PIDGEN2::isValidSite(1000));
    EXPECT_TRUE(PIDGEN2::OfficeSiteCheckDigit(95) == 6);
    EXPECT_TRUE(PIDGEN2::OfficeSiteCheckDigit(129) == 0);
}

/**
 * Retail keys: known valid keys and each rule that makes a key not valid.
 */
TEST(PIDGEN2, Retail) {
    checkValidate("111-1111111", PIDGEN2::KEY_RETAIL);
    checkValidate("095-1111111", PIDGEN2::KEY_RETAIL);
    checkValidate("0951111111", PIDGEN2::KEY_RETAIL);
    checkValidate("640-0000007", PIDGEN2::KEY_RETAIL);
    checkValidate("333-1111111", PIDGEN2::KEY_INVALID);  // site not permitted
    checkValidate("999-1111111", PIDGEN2::KEY_INVALID);  // site not permitted
    checkValidate("111-1111112", PIDGEN2::KEY_INVALID);  // digit sum
    checkValidate("000-0000000", PIDGEN2::KEY_INVALID);  // last digit 0
    checkValidate("111-1111180", PIDGEN2::KEY_INVALID);  // last digit 0
    checkValidate("111-111111", PIDGEN2::KEY_INVALID);   // 9 digits
    checkValidate("111-11111A1", PIDGEN2::KEY_INVALID);  // not a digit
    checkValidate("111-OEM-1111111", PIDGEN2::KEY_INVALID);

    PIDGEN2::KeyInfo info;
    EXPECT_TRUE(PIDGEN2::Validate("640-1234567", &info) == PIDGEN2::KEY_RETAIL);
    EXPECT_TRUE(info.site == 640 && info.serial == 123456);
}

/**
 * Office 97 keys: the fourth digit is the third digit plus 1.
 */
TEST(PIDGEN2, Office) {
    checkValidate("0956-1111111", PIDGEN2::KEY_OFFICE);
    checkValidate("1290-1111111", PIDGEN2::KEY_OFFICE);
    checkValidate("0957-1111111", PIDGEN2::KEY_INVALID);  // site check digit
    checkValidate("3334-1111111", PIDGEN2::KEY_INVALID);  // site not permitted
    checkValidate("0956-1111112", PIDGEN2::KEY_INVALID);  // digit sum
}

/**
 * OEM keys: day, year, the leading zero and the mod 7 check of the OEM group.
 */
TEST(PIDGEN2, OEM) {
    checkValidate("06099-OEM-0009516-11111", PIDGEN2::KEY_OEM);
    checkValidate("06099oem000951611111", PIDGEN2::KEY_OEM);
    checkValidate("06099000951611111", PIDGEN2::KEY_OEM);
    checkValidate("10000-OEM-0000007-00000", PIDGEN2::KEY_OEM);
    checkValidate("36602-OEM-0000007-99999", PIDGEN2::KEY_OEM);
    checkValidate("36702-OEM-0000007-00000", PIDGEN2::KEY_INVALID);  // day 367
    checkValidate("10003-OEM-0000007-00000", PIDGEN2::KEY_INVALID);  // year 03
    checkValidate("10094-OEM-0000007-00000", PIDGEN2::KEY_INVALID);  // year 94
    checkValidate("10095-OEM-1000006-00000", PIDGEN2::KEY_INVALID);  // first digit not 0
    checkValidate("10095-OEM-0000006-00000", PIDGEN2::KEY_INVALID);  // digit sum
    checkValidate("10095-OEM-0000070-00000", PIDGEN2::KEY_INVALID);  // last digit 0
    checkValidate("100-OEM-950000007-00000", PIDGEN2::KEY_INVALID);  // "OEM" at a wrong position

    PIDGEN2::KeyInfo info;
    EXPECT_TRUE(PIDGEN2::Validate("06099-OEM-0009516-11111", &info) == PIDGEN2::KEY_OEM);
    EXPECT_TRUE(info.day == 60 && info.year == 99 && info.serial == 951 && info.oemTail == 11111);
}

/**
 * Generate: known fields give the known keys, and fields out of range fail.
 */
TEST(PIDGEN2, Generate) {
    PIDGEN2::KeyInfo retail = {PIDGEN2::KEY_RETAIL, 95, 111111, 0, 0, 0};
    PIDGEN2::KeyInfo office = {PIDGEN2::KEY_OFFICE, 95, 111111, 0, 0, 0};
    PIDGEN2::KeyInfo oem = {PIDGEN2::KEY_OEM, 0, 951, 60, 99, 11111};
    checkGenerate(retail, "095-1111111");
    checkGenerate(office, "0956-1111111");
    checkGenerate(oem, "06099-OEM-0009516-11111");

    PIDGEN2::KeyInfo bad = retail;
    bad.site = 333;
    checkGenerate(bad, NULL);
    bad = retail;
    bad.serial = 1000000;
    checkGenerate(bad, NULL);
    bad = oem;
    bad.day = 0;
    checkGenerate(bad, NULL);
    bad = oem;
    bad.year = 3;
    checkGenerate(bad, NULL);
    bad = oem;
    bad.serial = 100000;
    checkGenerate(bad, NULL);
    bad.type = PIDGEN2::KEY_INVALID;
    checkGenerate(bad, NULL);
}

/**
 * Generate then validate: every generated key is valid and gives back its fields.
 */
TEST(PIDGEN2, GenerateThenValidate) {
    char key[PIDGEN2::KEY_BUFFER_SIZE];
    for (DWORD n = 0; n < 2000; n++) {
        PIDGEN2::KeyInfo in = {PIDGEN2::KEY_RETAIL, (n * 7) % 999, (n * 7919) % 1000000, 0, 0, 0};
        PIDGEN2::KeyInfo out;
        if (!PIDGEN2::isValidSite(in.site)) {
            continue;
        }
        in.type = (n & 1) ? PIDGEN2::KEY_OFFICE : PIDGEN2::KEY_RETAIL;
        EXPECT_TRUE(PIDGEN2::Generate(in, key));
        EXPECT_TRUE(PIDGEN2::Validate(key, &out) == in.type);
        EXPECT_TRUE(out.site == in.site && out.serial == in.serial);
    }
    for (DWORD n = 0; n < 2000; n++) {
        PIDGEN2::KeyInfo in = {PIDGEN2::KEY_OEM, 0, (n * 7919) % 100000, 1 + n % 366, PIDGEN2::OEMYearAt(n),
                               (n * 31) % 100000};
        PIDGEN2::KeyInfo out;
        EXPECT_TRUE(PIDGEN2::Generate(in, key));
        EXPECT_TRUE(PIDGEN2::Validate(key, &out) == PIDGEN2::KEY_OEM);
        EXPECT_TRUE(out.day == in.day && out.year == in.year && out.serial == in.serial && out.oemTail == in.oemTail);
    }
}
