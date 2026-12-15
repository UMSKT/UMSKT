/**
 * This file is a part of the UMSKT Project
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * @FileCreated 2026-12-14
 * @Maintainer Neo
 *
 * Tests for the crypto classes of crypto.h: BigNum, EllipticCurve, EcPoint
 * and Sha1, and for PIDGEN3::Curve.
 */

#include "umskt_test.h"
#include "test_vectors.h"

#include "crypto/crypto.h"
#include "libumskt/pidgen3/PIDGEN3.h"

#include <string.h>

using umskt::BigNum;
using umskt::EcPoint;
using umskt::EllipticCurve;

/**
 * Decimal text must read and write back without change, and invalid text
 * must give an empty BigNum.
 */
UT_TEST(Crypto_BigNumDecimal) {
    char out[128];
    BigNum a = BigNum::fromDecimal(kBink2E.p);
    UT_EXPECT(a.ok());
    UT_EXPECT(a.toDecimal(out, sizeof(out)));
    UT_EXPECT_STREQ(out, kBink2E.p);
    UT_EXPECT(!a.toDecimal(out, 10));
    UT_EXPECT(!BigNum::fromDecimal("x12").ok());
    UT_EXPECT(!BigNum::fromDecimal(NULL).ok());
    UT_EXPECT(BigNum::fromDecimal("0").isZero());
}

/**
 * Byte conversions in both orders, and the low 64 bits.
 */
UT_TEST(Crypto_BigNumBytes) {
    const uint8_t le[9] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09};
    uint8_t out[12];
    BigNum a = BigNum::fromBytesLE(le, 9);
    UT_EXPECT(a.numBytes() == 9);
    UT_EXPECT(a.low64() == 0x0807060504030201ULL);
    UT_EXPECT(a.toBytesLE(out, 12));
    UT_EXPECT(memcmp(out, le, 9) == 0 && out[9] == 0 && out[10] == 0 && out[11] == 0);
    UT_EXPECT(!a.toBytesLE(out, 8));
    UT_EXPECT(a.toBytesBE(out) == 9);
    UT_EXPECT(out[0] == 0x09 && out[8] == 0x01);
    BigNum b = BigNum::fromBytesBE(out, 9);
    UT_EXPECT(a.compare(b) == 0);
}

/**
 * Copy makes an independent value, and move empties the source.
 */
UT_TEST(Crypto_BigNumCopyMove) {
    BigNum a(1000u);
    BigNum b(a);
    b.addWord(1);
    UT_EXPECT(a.compare(BigNum(1000u)) == 0);
    UT_EXPECT(b.compare(BigNum(1001u)) == 0);
    BigNum c(static_cast<BigNum &&>(b));
    UT_EXPECT(!b.ok());
    UT_EXPECT(c.compare(BigNum(1001u)) == 0);
    b = c;
    UT_EXPECT(b.ok() && b.compare(c) == 0);
}

/**
 * Word operations and shifts.
 */
UT_TEST(Crypto_BigNumWordOps) {
    BigNum a(1u);
    UT_EXPECT(a.shiftLeft(100));
    UT_EXPECT(a.numBits() == 101);
    UT_EXPECT(a.maskBits(64));
    UT_EXPECT(a.isZero());
    a = BigNum(123456789u);
    UT_EXPECT(a.mulWord(1000u) && a.addWord(7u));
    UT_EXPECT(a.divWord(1000u) == 7u);
    UT_EXPECT(a.compare(BigNum(123456789u)) == 0);
    UT_EXPECT(a.isOdd());
    UT_EXPECT(a.shiftRight1());
    UT_EXPECT(a.compare(BigNum(61728394u)) == 0);
}

/**
 * Modular operations on the order of BINK 2E (a prime).
 */
UT_TEST(Crypto_BigNumModular) {
    BigNum n = BigNum::fromDecimal(kBink2E.n);
    BigNum k = BigNum::fromDecimal(kBink2E.priv);

    // k * k^-1 = 1 (mod n)
    BigNum inv(k);
    UT_EXPECT(inv.modInverse(n));
    BigNum one(k);
    UT_EXPECT(one.modMul(inv, n));
    UT_EXPECT(one.compare(BigNum(1u)) == 0);

    // sqrt(k^2) = k or n - k
    BigNum sq(k);
    UT_EXPECT(sq.modSqr(n));
    UT_EXPECT(sq.modSqrt(n));
    BigNum negK(n);
    UT_EXPECT(negK.sub(k));
    UT_EXPECT(sq.compare(k) == 0 || sq.compare(negK) == 0);

    // (k + (n - k)) mod n = 0, and (0 - k) mod n = n - k
    BigNum sum(k);
    UT_EXPECT(sum.modAdd(negK, n));
    UT_EXPECT(sum.isZero());
    UT_EXPECT(sum.modSub(k, n));
    UT_EXPECT(sum.compare(negK) == 0);
}

/**
 * Point arithmetic: 2G = G + G, (n + 1)G = G, and K = kG for BINK 2E.
 */
UT_TEST(Crypto_EcPoint) {
    EllipticCurve curve;
    UT_EXPECT(curve.init(BigNum::fromDecimal(kBink2E.p), BigNum::fromDecimal(kBink2E.a),
                         BigNum::fromDecimal(kBink2E.b)));
    BigNum gx = BigNum::fromDecimal(kBink2E.gx), gy = BigNum::fromDecimal(kBink2E.gy);
    EcPoint g(curve), a(curve), b(curve);
    UT_EXPECT(g.setAffine(gx, gy) && g.isOnCurve());

    BigNum x1, y1, x2, y2;
    UT_EXPECT(a.add(g, g) && a.getAffine(x1, y1));
    UT_EXPECT(b.multiply(g, BigNum(2u)) && b.getAffine(x2, y2));
    UT_EXPECT(x1.compare(x2) == 0 && y1.compare(y2) == 0);

    BigNum n1 = BigNum::fromDecimal(kBink2E.n);
    n1.addWord(1);
    UT_EXPECT(b.multiply(g, n1) && b.getAffine(x2, y2));
    UT_EXPECT(x2.compare(gx) == 0 && y2.compare(gy) == 0);

    // keys.json holds the private key k with K = kG.
    UT_EXPECT(b.multiply(g, BigNum::fromDecimal(kBink2E.priv)) && b.getAffine(x2, y2));
    UT_EXPECT(x2.compare(BigNum::fromDecimal(kBink2E.kx)) == 0);
    UT_EXPECT(y2.compare(BigNum::fromDecimal(kBink2E.ky)) == 0);
}

/**
 * The SHA-1 digest of "abc" (FIPS 180-1).
 */
UT_TEST(Crypto_Sha1) {
    static const uint8_t want[20] = {0xa9, 0x99, 0x3e, 0x36, 0x47, 0x06, 0x81, 0x6a, 0xba, 0x3e,
                                     0x25, 0x71, 0x78, 0x50, 0xc2, 0x6c, 0x9c, 0xd0, 0xd8, 0x9d};
    uint8_t digest[umskt::Sha1::kDigestLength];
    umskt::Sha1::digest((const uint8_t *)"abc", 3, digest);
    UT_EXPECT(memcmp(digest, want, 20) == 0);
}

/**
 * PIDGEN3::Curve must load a valid BINK, accept one without a private key
 * for validation only, and refuse a point that is not on the curve.
 */
UT_TEST(Crypto_PIDGEN3Curve) {
    const TestCurve &c = kBink2E;
    PIDGEN3::Curve full, verifyOnly, bad;
    UT_EXPECT(full.load(c.p, c.a, c.b, c.gx, c.gy, c.kx, c.ky, c.n, c.priv));
    UT_EXPECT(full.canGenerate());
    UT_EXPECT(verifyOnly.load(c.p, c.a, c.b, c.gx, c.gy, c.kx, c.ky, NULL, ""));
    UT_EXPECT(!verifyOnly.canGenerate());
    UT_EXPECT(!bad.load(c.p, c.a, c.b, c.gx, c.gy, c.kx, c.gy, c.n, c.priv));
}
