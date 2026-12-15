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
    PIDGEN3::RawKey raw = {0, 0};
    PIDGEN3::BINK1998::Fields in{1, 640123456u, 0x0ABCDEFu, 0x00ABCDEF01234567ULL}, out{};

    PIDGEN3::BINK1998::Pack(raw, in);
    PIDGEN3::BINK1998::Unpack(raw, out);
    EXPECT_TRUE(out.upgrade == 1);
    EXPECT_TRUE(out.serial == 640123456u);
    EXPECT_TRUE(out.hash == 0x0ABCDEFu);
    EXPECT_TRUE(out.signature == 0x00ABCDEF01234567ULL);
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

        PIDGEN3::BINK1998::Fields f{};
        EXPECT_TRUE(PIDGEN3::BINK1998::Verify(c.curve, key, &f));
        EXPECT_TRUE(f.serial == wantSerial);
        EXPECT_TRUE(f.upgrade == wantUpgrade);
    }
}

/**
 * Pack followed by Unpack must give the same BINK2002 fields.
 */
TEST(BINK2002, PackUnpack) {
    PIDGEN3::RawKey raw = {0, 0};
    PIDGEN3::BINK2002::Fields in{1, 640, 0x12345678u & 0x7FFFFFFFu, 0x1234567890ABCULL, 0x2AB, 0}, out{};

    PIDGEN3::BINK2002::Pack(raw, in);
    PIDGEN3::BINK2002::Unpack(raw, out);
    EXPECT_TRUE(out.upgrade == 1);
    EXPECT_TRUE(out.channelID == 640);
    EXPECT_TRUE(out.hash == (0x12345678u & 0x7FFFFFFFu));
    EXPECT_TRUE(out.signature == 0x1234567890ABCULL);
    EXPECT_TRUE(out.authInfo == 0x2AB);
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

        PIDGEN3::RawKey raw = {0, 0};
        PIDGEN3::BINK2002::Fields f{};
        PIDGEN3::unbase24(raw, key);
        PIDGEN3::BINK2002::Unpack(raw, f);
        EXPECT_TRUE(f.channelID == wantChannel);
        EXPECT_TRUE(f.authInfo == wantAuth);
        EXPECT_TRUE(f.upgrade == wantUpgrade);
    }
}

/**
 * Both schemes must satisfy the KeyLayout concept of Scheme.h.
 */
static_assert(umskt::KeyLayout<PIDGEN3::BINK1998>);
static_assert(umskt::KeyLayout<PIDGEN3::BINK2002>);

/**
 * A typed test fixture for the properties that every key layout must have.
 */
template <class L>
class KeyLayoutTest : public ::testing::Test {};

typedef ::testing::Types<PIDGEN3::BINK1998, PIDGEN3::BINK2002> KeyLayouts;
TYPED_TEST_SUITE(KeyLayoutTest, KeyLayouts);

/**
 * For each layout: Unpack, then Pack, then Base24 and back must give the
 * same raw value for many pseudo-random keys of up to 114 bits.
 */
TYPED_TEST(KeyLayoutTest, RawRoundTrip) {
    QWORD state = 0x9E3779B97F4A7C15ULL;
    for (int i = 0; i < 2000; i++) {
        // xorshift64: a deterministic source of test bits.
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        PIDGEN3::RawKey raw = {state, (state * 0xD1B54A32D192ED03ULL) & BITMASK(50)};

        typename TypeParam::Fields f{};
        PIDGEN3::RawKey packed = {0, 0}, decoded = {0, 0};
        TypeParam::Unpack(raw, f);
        TypeParam::Pack(packed, f);
        EXPECT_EQ(packed[0], raw[0]);
        EXPECT_EQ(packed[1], raw[1]);

        char key[PK_LENGTH + NULL_TERMINATOR];
        PIDGEN3::base24(key, packed);
        PIDGEN3::unbase24(decoded, key);
        EXPECT_EQ(decoded[0], raw[0]);
        EXPECT_EQ(decoded[1], raw[1]);
    }
}

/**
 * A progress sink that counts the reports and the line breaks.
 */
class RecordingSink final : public ProgressSink {
public:
    /** Count a report and keep its phase. */
    void report(int phase, unsigned current, unsigned total) override {
        (void)current;
        (void)total;
        reports++;
        lastPhase = phase;
    }

    /** Count a line break. */
    void lineBreak() override { breaks++; }

    unsigned reports = 0;
    unsigned breaks = 0;
    int lastPhase = -1;
};

/**
 * A C++ sink receives the reports of a key search. A line break is sent one
 * time until the next report.
 */
TEST(Progress, SinkReceivesReports) {
    LoadedCurve c(kBink2E);
    RecordingSink sink;
    char key[PK_LENGTH + NULL_TERMINATOR];

    UMSKT::setProgressSink(&sink);
    EXPECT_TRUE(PIDGEN3::BINK1998::Generate(c.curve, 640000000u, 0, key));
    UMSKT::suspendProgressLine();
    UMSKT::suspendProgressLine();
    UMSKT::setProgressSink(NULL);
    UMSKT::reportProgress(UMSKT_PROGRESS_GEN, 1, 2);

    EXPECT_GE(sink.reports, 3u);
    EXPECT_EQ(sink.lastPhase, (int)UMSKT_PROGRESS_GEN);
    EXPECT_EQ(sink.breaks, 1u);
}

/**
 * Counts the calls of progressCounter.
 */
struct CallbackCounts {
    unsigned reports;
    unsigned breaks;
};

/**
 * A C progress callback for the test: it counts the calls.
 *
 * @param phase Progress phase.
 * @param current Not used.
 * @param total Not used.
 * @param user Pointer to a CallbackCounts.
 */
static void progressCounter(int phase, unsigned current, unsigned total, void *user) {
    (void)current;
    (void)total;
    CallbackCounts *counts = static_cast<CallbackCounts *>(user);
    if (phase == UMSKT_PROGRESS_BREAK) {
        counts->breaks++;
    } else {
        counts->reports++;
    }
}

/**
 * The C callback of setProgress receives reports through the adapter sink,
 * and setProgress(NULL, NULL) stops them.
 */
TEST(Progress, CallbackAdapter) {
    CallbackCounts counts = {0, 0};
    UMSKT::setProgress(progressCounter, &counts);
    UMSKT::reportProgress(UMSKT_PROGRESS_GEN, 1, 2);
    UMSKT::suspendProgressLine();
    UMSKT::setProgress(NULL, NULL);
    UMSKT::reportProgress(UMSKT_PROGRESS_GEN, 2, 2);
    EXPECT_EQ(counts.reports, 1u);
    EXPECT_EQ(counts.breaks, 1u);
}
