/**
 * This file is a part of the UMSKT Project
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * @FileCreated 2026-12-14
 * @Maintainer Neo
 *
 * Known-vector tests for PIDGEN3: Base24 coding, BINK1998 and BINK2002.
 * The two known keys come from the unit tests on the neo-refactor branch.
 */

#include <gtest/gtest.h>
#include "test_vectors.h"

#include "libumskt/pidgen3/BINK1998.h"
#include "libumskt/pidgen3/BINK2002.h"

/** Number of generate-then-validate rounds in each round-trip test. */
static const int kRoundTrips = 16;

/** Known valid BINK1998 key for BINK 2E, without dashes. */
static const char kKey1998[] = "7KWK79W7H4T64D6DB8V7BW7MW";

/** Known valid BINK2002 key for BINK 54, without dashes. */
static const char kKey2002[] = "QX7C76668GRHTTC9XXD64QKVM";

/**
 * The PIDGEN3 curve of one BINK, loaded from test parameters.
 */
struct LoadedCurve {
    PIDGEN3::Curve curve;
    bool loaded;

    /**
     * Load the curve, the generator, the public key, the order and the
     * private key of a BINK.
     *
     * @param c Curve parameters as decimal strings.
     */
    explicit LoadedCurve(const TestCurve &c)
        : loaded(curve.load(c.p, c.a, c.b, c.gx, c.gy, c.kx, c.ky, c.n, c.priv)) {}
};

/**
 * Copy a key string into the fixed-size buffer that the PIDGEN3 functions use.
 *
 * @param dst Destination buffer.
 * @param src Key with 25 characters and no dashes.
 */
static void copyKey(char (&dst)[PK_LENGTH + NULL_TERMINATOR], const char *src) {
    memset(dst, 0, sizeof(dst));
    strncpy(dst, src, PK_LENGTH);
}

/**
 * Base24 decode and encode of a known key must give the same key.
 */
TEST(PIDGEN3, Base24RoundTrip) {
    BYTE raw[16];
    char key[PK_LENGTH + NULL_TERMINATOR];

    PIDGEN3::unbase24(raw, kKey1998);
    PIDGEN3::base24(key, raw);
    EXPECT_STREQ(key, kKey1998);

    PIDGEN3::unbase24(raw, kKey2002);
    PIDGEN3::base24(key, raw);
    EXPECT_STREQ(key, kKey2002);
}

/**
 * Base24 decode must ignore dashes in the key.
 */
TEST(PIDGEN3, Base24IgnoresDashes) {
    BYTE a[16], b[16];
    PIDGEN3::unbase24(a, "7KWK7-9W7H4-T64D6-DB8V7-BW7MW");
    PIDGEN3::unbase24(b, kKey1998);
    EXPECT_TRUE(memcmp(a, b, sizeof(a)) == 0);
}

/**
 * The public key of each test BINK must be on its curve.
 */
TEST(PIDGEN3, PublicKeysOnCurve) {
    LoadedCurve c2e(kBink2E);
    LoadedCurve c54(kBink54);
    EXPECT_TRUE(c2e.loaded && c54.loaded);
    EXPECT_TRUE(c2e.curve.publicKey.isOnCurve() && c2e.curve.generator.isOnCurve());
    EXPECT_TRUE(c54.curve.publicKey.isOnCurve() && c54.curve.generator.isOnCurve());
}

/**
 * Pack followed by Unpack must give the same BINK1998 fields.
 */
TEST(BINK1998, PackUnpack) {
    QWORD raw[2] = {0, 0};
    BOOL upgrade = 0;
    DWORD serial = 0, hash = 0;
    QWORD sig = 0;

    PIDGEN3::BINK1998::Pack(raw, 1, 640123456u, 0x0ABCDEFu, 0x00ABCDEF01234567ULL);
    PIDGEN3::BINK1998::Unpack(raw, upgrade, serial, hash, sig);
    EXPECT_TRUE(upgrade == 1);
    EXPECT_TRUE(serial == 640123456u);
    EXPECT_TRUE(hash == 0x0ABCDEFu);
    EXPECT_TRUE(sig == 0x00ABCDEF01234567ULL);
}

/**
 * The known BINK1998 key must be valid for BINK 2E.
 */
TEST(BINK1998, ValidateKnownKey) {
    LoadedCurve c(kBink2E);
    char key[PK_LENGTH + NULL_TERMINATOR];
    copyKey(key, kKey1998);
    EXPECT_TRUE(PIDGEN3::BINK1998::Verify(c.curve, key));
}

/**
 * A changed BINK1998 key and the BINK2002 test key must not be valid for BINK 2E.
 */
TEST(BINK1998, RejectInvalidKey) {
    LoadedCurve c(kBink2E);
    char key[PK_LENGTH + NULL_TERMINATOR];
    copyKey(key, "7KWK79W7H4T64D6DB8V7BW7MB");
    EXPECT_TRUE(!PIDGEN3::BINK1998::Verify(c.curve, key));
    copyKey(key, kKey2002);
    EXPECT_TRUE(!PIDGEN3::BINK1998::Verify(c.curve, key));
}

/**
 * Each generated BINK1998 key must be valid and must hold the requested
 * serial and upgrade flag.
 */
TEST(BINK1998, GenerateRoundTrip) {
    LoadedCurve c(kBink2E);

    EXPECT_TRUE(c.loaded);
    for (int i = 0; i < kRoundTrips; i++) {
        char key[PK_LENGTH + NULL_TERMINATOR];
        DWORD wantSerial = 640000000u + (DWORD)(i * 37311);
        BOOL wantUpgrade = (i & 1);
        memset(key, 0, sizeof(key));
        EXPECT_TRUE(PIDGEN3::BINK1998::Generate(c.curve, wantSerial, wantUpgrade, key));
        EXPECT_TRUE(PIDGEN3::BINK1998::Verify(c.curve, key));

        QWORD raw[2] = {0, 0};
        BOOL upgrade = 0;
        DWORD serial = 0, hash = 0;
        QWORD sig = 0;
        PIDGEN3::unbase24((BYTE *)raw, key);
        PIDGEN3::BINK1998::Unpack(raw, upgrade, serial, hash, sig);
        EXPECT_TRUE(serial == wantSerial);
        EXPECT_TRUE(upgrade == wantUpgrade);
    }
}

/**
 * Pack followed by Unpack must give the same BINK2002 fields.
 */
TEST(BINK2002, PackUnpack) {
    QWORD raw[2] = {0, 0};
    BOOL upgrade = 0;
    DWORD channel = 0, hash = 0, auth = 0;
    QWORD sig = 0;

    PIDGEN3::BINK2002::Pack(raw, 1, 640, 0x12345678u & 0x7FFFFFFFu, 0x1234567890ABCULL, 0x2AB);
    PIDGEN3::BINK2002::Unpack(raw, upgrade, channel, hash, sig, auth);
    EXPECT_TRUE(upgrade == 1);
    EXPECT_TRUE(channel == 640);
    EXPECT_TRUE(hash == (0x12345678u & 0x7FFFFFFFu));
    EXPECT_TRUE(sig == 0x1234567890ABCULL);
    EXPECT_TRUE(auth == 0x2AB);
}

/**
 * The known BINK2002 key must be valid for BINK 54.
 */
TEST(BINK2002, ValidateKnownKey) {
    LoadedCurve c(kBink54);
    char key[PK_LENGTH + NULL_TERMINATOR];
    copyKey(key, kKey2002);
    EXPECT_TRUE(PIDGEN3::BINK2002::Verify(c.curve, NULL, key));
}

/**
 * A changed BINK2002 key and the BINK1998 test key must not be valid for BINK 54.
 */
TEST(BINK2002, RejectInvalidKey) {
    LoadedCurve c(kBink54);
    char key[PK_LENGTH + NULL_TERMINATOR];
    copyKey(key, "QX7C76668GRHTTC9XXD64QKV7");
    EXPECT_TRUE(!PIDGEN3::BINK2002::Verify(c.curve, NULL, key));
    copyKey(key, kKey1998);
    EXPECT_TRUE(!PIDGEN3::BINK2002::Verify(c.curve, NULL, key));
}

/**
 * Each generated BINK2002 key must be valid, must hold the requested
 * channel ID, authentication data and upgrade flag, and must have a serial
 * in the requested range.
 */
TEST(BINK2002, GenerateRoundTrip) {
    LoadedCurve c(kBink54);
    EXPECT_TRUE(c.loaded);
    const DWORD serMin = 500000, serMax = 999999;
    for (int i = 0; i < kRoundTrips; i++) {
        char key[PK_LENGTH + NULL_TERMINATOR];
        DWORD wantChannel = 100 + (DWORD)i * 50;
        DWORD wantAuth = (DWORD)(i * 61) & 0x3FF;
        BOOL wantUpgrade = (i & 1);
        memset(key, 0, sizeof(key));
        EXPECT_TRUE(PIDGEN3::BINK2002::Generate(c.curve, wantChannel, wantAuth, wantUpgrade,
                                              serMin, serMax, key));

        DWORD serial = 0xFFFFFFFFu;
        EXPECT_TRUE(PIDGEN3::BINK2002::Verify(c.curve, &serial, key));
        EXPECT_TRUE(serial >= serMin && serial <= serMax);

        QWORD raw[2] = {0, 0};
        BOOL upgrade = 0;
        DWORD channel = 0, hash = 0, auth = 0;
        QWORD sig = 0;
        PIDGEN3::unbase24((BYTE *)raw, key);
        PIDGEN3::BINK2002::Unpack(raw, upgrade, channel, hash, sig, auth);
        EXPECT_TRUE(channel == wantChannel);
        EXPECT_TRUE(auth == wantAuth);
        EXPECT_TRUE(upgrade == wantUpgrade);
    }
}
