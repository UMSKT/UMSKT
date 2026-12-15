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

#include <gtest/gtest.h>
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
TEST(Crypto, BigNumDecimal) {
    char out[128];
    BigNum a = BigNum::fromDecimal(kBink2E.p);
    EXPECT_TRUE(a.ok());
    EXPECT_TRUE(a.toDecimal(out, sizeof(out)));
    EXPECT_STREQ(out, kBink2E.p);
    EXPECT_TRUE(!a.toDecimal(out, 10));
    EXPECT_TRUE(!BigNum::fromDecimal("x12").ok());
    EXPECT_TRUE(!BigNum::fromDecimal(NULL).ok());
    EXPECT_TRUE(BigNum::fromDecimal("0").isZero());
}

/**
 * Byte conversions in both orders, and the low 64 bits.
 */
TEST(Crypto, BigNumBytes) {
    const uint8_t le[9] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09};
    uint8_t out[12];
    BigNum a = BigNum::fromBytesLE(le, 9);
    EXPECT_TRUE(a.numBytes() == 9);
    EXPECT_TRUE(a.low64() == 0x0807060504030201ULL);
    EXPECT_TRUE(a.toBytesLE(out, 12));
    EXPECT_TRUE(memcmp(out, le, 9) == 0 && out[9] == 0 && out[10] == 0 && out[11] == 0);
    EXPECT_TRUE(!a.toBytesLE(out, 8));
    EXPECT_TRUE(a.toBytesBE(out) == 9);
    EXPECT_TRUE(out[0] == 0x09 && out[8] == 0x01);
    BigNum b = BigNum::fromBytesBE(out, 9);
    EXPECT_TRUE(a.compare(b) == 0);
}

/**
 * Copy makes an independent value, and move empties the source.
 */
TEST(Crypto, BigNumCopyMove) {
    BigNum a(1000u);
    BigNum b(a);
    b.addWord(1);
    EXPECT_TRUE(a.compare(BigNum(1000u)) == 0);
    EXPECT_TRUE(b.compare(BigNum(1001u)) == 0);
    BigNum c(static_cast<BigNum &&>(b));
    EXPECT_TRUE(!b.ok());
    EXPECT_TRUE(c.compare(BigNum(1001u)) == 0);
    b = c;
    EXPECT_TRUE(b.ok() && b.compare(c) == 0);
}

/**
 * Word operations and shifts.
 */
TEST(Crypto, BigNumWordOps) {
    BigNum a(1u);
    EXPECT_TRUE(a.shiftLeft(100));
    EXPECT_TRUE(a.numBits() == 101);
    EXPECT_TRUE(a.maskBits(64));
    EXPECT_TRUE(a.isZero());
    a = BigNum(123456789u);
    EXPECT_TRUE(a.mulWord(1000u) && a.addWord(7u));
    EXPECT_TRUE(a.divWord(1000u) == 7u);
    EXPECT_TRUE(a.compare(BigNum(123456789u)) == 0);
    EXPECT_TRUE(a.isOdd());
    EXPECT_TRUE(a.shiftRight1());
    EXPECT_TRUE(a.compare(BigNum(61728394u)) == 0);
}

/**
 * Modular operations on the order of BINK 2E (a prime).
 */
TEST(Crypto, BigNumModular) {
    BigNum n = BigNum::fromDecimal(kBink2E.n);
    BigNum k = BigNum::fromDecimal(kBink2E.priv);

    // k * k^-1 = 1 (mod n)
    BigNum inv(k);
    EXPECT_TRUE(inv.modInverse(n));
    BigNum one(k);
    EXPECT_TRUE(one.modMul(inv, n));
    EXPECT_TRUE(one.compare(BigNum(1u)) == 0);

    // sqrt(k^2) = k or n - k
    BigNum sq(k);
    EXPECT_TRUE(sq.modSqr(n));
    EXPECT_TRUE(sq.modSqrt(n));
    BigNum negK(n);
    EXPECT_TRUE(negK.sub(k));
    EXPECT_TRUE(sq.compare(k) == 0 || sq.compare(negK) == 0);

    // (k + (n - k)) mod n = 0, and (0 - k) mod n = n - k
    BigNum sum(k);
    EXPECT_TRUE(sum.modAdd(negK, n));
    EXPECT_TRUE(sum.isZero());
    EXPECT_TRUE(sum.modSub(k, n));
    EXPECT_TRUE(sum.compare(negK) == 0);
}

/**
 * Point arithmetic: 2G = G + G, (n + 1)G = G, and K = kG for BINK 2E.
 */
TEST(Crypto, EcPoint) {
    EllipticCurve curve;
    EXPECT_TRUE(curve.init(BigNum::fromDecimal(kBink2E.p), BigNum::fromDecimal(kBink2E.a),
                         BigNum::fromDecimal(kBink2E.b)));
    BigNum gx = BigNum::fromDecimal(kBink2E.gx), gy = BigNum::fromDecimal(kBink2E.gy);
    EcPoint g(curve), a(curve), b(curve);
    EXPECT_TRUE(g.setAffine(gx, gy) && g.isOnCurve());

    BigNum x1, y1, x2, y2;
    EXPECT_TRUE(a.add(g, g) && a.getAffine(x1, y1));
    EXPECT_TRUE(b.multiply(g, BigNum(2u)) && b.getAffine(x2, y2));
    EXPECT_TRUE(x1.compare(x2) == 0 && y1.compare(y2) == 0);

    BigNum n1 = BigNum::fromDecimal(kBink2E.n);
    n1.addWord(1);
    EXPECT_TRUE(b.multiply(g, n1) && b.getAffine(x2, y2));
    EXPECT_TRUE(x2.compare(gx) == 0 && y2.compare(gy) == 0);

    // keys.json holds the private key k with K = kG.
    EXPECT_TRUE(b.multiply(g, BigNum::fromDecimal(kBink2E.priv)) && b.getAffine(x2, y2));
    EXPECT_TRUE(x2.compare(BigNum::fromDecimal(kBink2E.kx)) == 0);
    EXPECT_TRUE(y2.compare(BigNum::fromDecimal(kBink2E.ky)) == 0);
}

/**
 * The OwnedHandle mixin: a move gives the C object to the new owner and
 * empties the old one. A self-move keeps the object.
 */
TEST(Crypto, OwnedHandleMove) {
    BigNum a(7u);
    BigNum &alias = a;
    a = static_cast<BigNum &&>(alias);
    EXPECT_TRUE(a.ok() && a.compare(BigNum(7u)) == 0);

    BigNum empty = BigNum::fromDecimal("not a number");
    EXPECT_FALSE(empty.ok());
    a = empty;
    EXPECT_FALSE(a.ok());

    EllipticCurve curve;
    EXPECT_FALSE(curve.ok());
    EXPECT_TRUE(curve.init(BigNum::fromDecimal(kBink2E.p), BigNum::fromDecimal(kBink2E.a),
                         BigNum::fromDecimal(kBink2E.b)));
    EllipticCurve moved(static_cast<EllipticCurve &&>(curve));
    EXPECT_FALSE(curve.ok());
    EXPECT_TRUE(moved.ok());

    EcPoint g(moved);
    EXPECT_TRUE(g.setAffine(BigNum::fromDecimal(kBink2E.gx), BigNum::fromDecimal(kBink2E.gy)));
    EcPoint h;
    EXPECT_FALSE(h.ok());
    h = static_cast<EcPoint &&>(g);
    EXPECT_FALSE(g.ok());
    EXPECT_TRUE(h.ok() && h.isOnCurve());

    EcPoint &self = h;
    h = static_cast<EcPoint &&>(self);
    EXPECT_TRUE(h.ok() && h.isOnCurve());
}

/**
 * The SHA-1 digest of "abc" (FIPS 180-1).
 */
TEST(Crypto, Sha1) {
    static const uint8_t want[20] = {0xa9, 0x99, 0x3e, 0x36, 0x47, 0x06, 0x81, 0x6a, 0xba, 0x3e,
                                     0x25, 0x71, 0x78, 0x50, 0xc2, 0x6c, 0x9c, 0xd0, 0xd8, 0x9d};
    uint8_t digest[umskt::Sha1::kDigestLength];
    umskt::Sha1::digest((const uint8_t *)"abc", 3, digest);
    EXPECT_TRUE(memcmp(digest, want, 20) == 0);
}

/**
 * PIDGEN3::Curve must load a valid BINK, accept one without a private key
 * for validation only, and refuse a point that is not on the curve.
 */
TEST(Crypto, PIDGEN3Curve) {
    const TestCurve &c = kBink2E;
    PIDGEN3::Curve full, verifyOnly, bad;
    EXPECT_TRUE(full.load(c.p, c.a, c.b, c.gx, c.gy, c.kx, c.ky, c.n, c.priv));
    EXPECT_TRUE(full.canGenerate());
    EXPECT_TRUE(verifyOnly.load(c.p, c.a, c.b, c.gx, c.gy, c.kx, c.ky, NULL, ""));
    EXPECT_TRUE(!verifyOnly.canGenerate());
    EXPECT_TRUE(!bad.load(c.p, c.a, c.b, c.gx, c.gy, c.kx, c.gy, c.n, c.priv));
}
