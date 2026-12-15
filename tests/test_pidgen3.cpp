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

#include "umskt_test.h"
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
 * Elliptic curve objects for one BINK. The constructor loads the curve and
 * the destructor frees all objects.
 */
struct LoadedCurve {
    EC_GROUP *group;
    EC_POINT *gen;
    EC_POINT *pub;
    BIGNUM *order;
    BIGNUM *priv;

    /**
     * Load the curve, the generator, the public key, the order and the
     * private key of a BINK.
     *
     * @param c Curve parameters as decimal strings.
     */
    explicit LoadedCurve(const TestCurve &c) : gen(0), pub(0), order(BN_new()), priv(BN_new()) {
        group = PIDGEN3::initializeEllipticCurve(c.p, c.a, c.b, c.gx, c.gy, c.kx, c.ky, gen, pub);
        BN_dec2bn(&order, c.n);
        BN_dec2bn(&priv, c.priv);
    }

    /**
     * Free all curve objects.
     */
    ~LoadedCurve() {
        BN_free(order);
        BN_free(priv);
        EC_POINT_free(gen);
        EC_POINT_free(pub);
        EC_GROUP_free(group);
    }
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
UT_TEST(PIDGEN3_Base24RoundTrip) {
    BYTE raw[16];
    char key[PK_LENGTH + NULL_TERMINATOR];

    PIDGEN3::unbase24(raw, kKey1998);
    PIDGEN3::base24(key, raw);
    UT_EXPECT_STREQ(key, kKey1998);

    PIDGEN3::unbase24(raw, kKey2002);
    PIDGEN3::base24(key, raw);
    UT_EXPECT_STREQ(key, kKey2002);
}

/**
 * Base24 decode must ignore dashes in the key.
 */
UT_TEST(PIDGEN3_Base24IgnoresDashes) {
    BYTE a[16], b[16];
    PIDGEN3::unbase24(a, "7KWK7-9W7H4-T64D6-DB8V7-BW7MW");
    PIDGEN3::unbase24(b, kKey1998);
    UT_EXPECT(memcmp(a, b, sizeof(a)) == 0);
}

/**
 * The public key of each test BINK must be on its curve.
 */
UT_TEST(PIDGEN3_PublicKeysOnCurve) {
    LoadedCurve c2e(kBink2E);
    LoadedCurve c54(kBink54);
    UT_EXPECT(EC_POINT_is_on_curve(c2e.group, c2e.pub, NULL) == 1);
    UT_EXPECT(EC_POINT_is_on_curve(c2e.group, c2e.gen, NULL) == 1);
    UT_EXPECT(EC_POINT_is_on_curve(c54.group, c54.pub, NULL) == 1);
    UT_EXPECT(EC_POINT_is_on_curve(c54.group, c54.gen, NULL) == 1);
}

/**
 * Pack followed by Unpack must give the same BINK1998 fields.
 */
UT_TEST(BINK1998_PackUnpack) {
    QWORD raw[2] = {0, 0};
    BOOL upgrade = 0;
    DWORD serial = 0, hash = 0;
    QWORD sig = 0;

    PIDGEN3::BINK1998::Pack(raw, 1, 640123456u, 0x0ABCDEFu, 0x00ABCDEF01234567ULL);
    PIDGEN3::BINK1998::Unpack(raw, upgrade, serial, hash, sig);
    UT_EXPECT(upgrade == 1);
    UT_EXPECT(serial == 640123456u);
    UT_EXPECT(hash == 0x0ABCDEFu);
    UT_EXPECT(sig == 0x00ABCDEF01234567ULL);
}

/**
 * The known BINK1998 key must be valid for BINK 2E.
 */
UT_TEST(BINK1998_ValidateKnownKey) {
    LoadedCurve c(kBink2E);
    char key[PK_LENGTH + NULL_TERMINATOR];
    copyKey(key, kKey1998);
    UT_EXPECT(PIDGEN3::BINK1998::Verify(c.group, c.gen, c.pub, key));
}

/**
 * A changed BINK1998 key and the BINK2002 test key must not be valid for BINK 2E.
 */
UT_TEST(BINK1998_RejectInvalidKey) {
    LoadedCurve c(kBink2E);
    char key[PK_LENGTH + NULL_TERMINATOR];
    copyKey(key, "7KWK79W7H4T64D6DB8V7BW7MB");
    UT_EXPECT(!PIDGEN3::BINK1998::Verify(c.group, c.gen, c.pub, key));
    copyKey(key, kKey2002);
    UT_EXPECT(!PIDGEN3::BINK1998::Verify(c.group, c.gen, c.pub, key));
}

/**
 * Each generated BINK1998 key must be valid and must hold the requested
 * serial and upgrade flag.
 */
UT_TEST(BINK1998_GenerateRoundTrip) {
    LoadedCurve c(kBink2E);

    // BINK1998::Generate expects the negated private key (n - k), as cli.cpp
    // gives it. BINK2002::Generate expects k. Stage 3 removes this difference.
    BN_sub(c.priv, c.order, c.priv);
    for (int i = 0; i < kRoundTrips; i++) {
        char key[PK_LENGTH + NULL_TERMINATOR];
        DWORD wantSerial = 640000000u + (DWORD)(i * 37311);
        BOOL wantUpgrade = (i & 1);
        memset(key, 0, sizeof(key));
        PIDGEN3::BINK1998::Generate(c.group, c.gen, c.order, c.priv, wantSerial, wantUpgrade, key);
        UT_EXPECT(PIDGEN3::BINK1998::Verify(c.group, c.gen, c.pub, key));

        QWORD raw[2] = {0, 0};
        BOOL upgrade = 0;
        DWORD serial = 0, hash = 0;
        QWORD sig = 0;
        PIDGEN3::unbase24((BYTE *)raw, key);
        PIDGEN3::BINK1998::Unpack(raw, upgrade, serial, hash, sig);
        UT_EXPECT(serial == wantSerial);
        UT_EXPECT(upgrade == wantUpgrade);
    }
}

/**
 * Pack followed by Unpack must give the same BINK2002 fields.
 */
UT_TEST(BINK2002_PackUnpack) {
    QWORD raw[2] = {0, 0};
    BOOL upgrade = 0;
    DWORD channel = 0, hash = 0, auth = 0;
    QWORD sig = 0;

    PIDGEN3::BINK2002::Pack(raw, 1, 640, 0x12345678u & 0x7FFFFFFFu, 0x1234567890ABCULL, 0x2AB);
    PIDGEN3::BINK2002::Unpack(raw, upgrade, channel, hash, sig, auth);
    UT_EXPECT(upgrade == 1);
    UT_EXPECT(channel == 640);
    UT_EXPECT(hash == (0x12345678u & 0x7FFFFFFFu));
    UT_EXPECT(sig == 0x1234567890ABCULL);
    UT_EXPECT(auth == 0x2AB);
}

/**
 * The known BINK2002 key must be valid for BINK 54.
 */
UT_TEST(BINK2002_ValidateKnownKey) {
    LoadedCurve c(kBink54);
    char key[PK_LENGTH + NULL_TERMINATOR];
    copyKey(key, kKey2002);
    UT_EXPECT(PIDGEN3::BINK2002::Verify(c.group, c.gen, c.pub, NULL, key));
}

/**
 * A changed BINK2002 key and the BINK1998 test key must not be valid for BINK 54.
 */
UT_TEST(BINK2002_RejectInvalidKey) {
    LoadedCurve c(kBink54);
    char key[PK_LENGTH + NULL_TERMINATOR];
    copyKey(key, "QX7C76668GRHTTC9XXD64QKV7");
    UT_EXPECT(!PIDGEN3::BINK2002::Verify(c.group, c.gen, c.pub, NULL, key));
    copyKey(key, kKey1998);
    UT_EXPECT(!PIDGEN3::BINK2002::Verify(c.group, c.gen, c.pub, NULL, key));
}

/**
 * Each generated BINK2002 key must be valid, must hold the requested
 * channel ID, authentication data and upgrade flag, and must have a serial
 * in the requested range.
 */
UT_TEST(BINK2002_GenerateRoundTrip) {
    LoadedCurve c(kBink54);
    const DWORD serMin = 500000, serMax = 999999;
    for (int i = 0; i < kRoundTrips; i++) {
        char key[PK_LENGTH + NULL_TERMINATOR];
        DWORD wantChannel = 100 + (DWORD)i * 50;
        DWORD wantAuth = (DWORD)(i * 61) & 0x3FF;
        BOOL wantUpgrade = (i & 1);
        memset(key, 0, sizeof(key));
        PIDGEN3::BINK2002::Generate(c.group, c.gen, c.order, c.priv, wantChannel, wantAuth, wantUpgrade,
                                    serMin, serMax, key);

        DWORD serial = 0xFFFFFFFFu;
        UT_EXPECT(PIDGEN3::BINK2002::Verify(c.group, c.gen, c.pub, &serial, key));
        UT_EXPECT(serial >= serMin && serial <= serMax);

        QWORD raw[2] = {0, 0};
        BOOL upgrade = 0;
        DWORD channel = 0, hash = 0, auth = 0;
        QWORD sig = 0;
        PIDGEN3::unbase24((BYTE *)raw, key);
        PIDGEN3::BINK2002::Unpack(raw, upgrade, channel, hash, sig, auth);
        UT_EXPECT(channel == wantChannel);
        UT_EXPECT(auth == wantAuth);
        UT_EXPECT(upgrade == wantUpgrade);
    }
}
