/**
 * This file is a part of the UMSKT Project
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * @FileCreated 2026-12-14
 * @Maintainer Neo
 *
 * Known-vector tests for the bundled big-number, elliptic-curve and SHA-1 code.
 * The expected big-number values were calculated with Python integers.
 */

#include <stdlib.h>

#include <gtest/gtest.h>
#include "test_vectors.h"

#include "crypto/mini_openssl.h"
#include "crypto/bn_kernels.h"

static const char kA[] = "123456789012345678901234567890123456789012345678901234567890";
static const char kB[] = "987654321098765432109876543210987654321098765432109876543210";

/**
 * Parse a decimal string into a new BIGNUM.
 *
 * @param dec Decimal string.
 * @return New BIGNUM. The caller frees it with BN_free.
 */
static BIGNUM *bn(const char *dec) {
    BIGNUM *r = BN_new();
    BN_dec2bn(&r, dec);
    return r;
}

/**
 * Compare a BIGNUM with a decimal string.
 *
 * @param v        Value to check.
 * @param expected Expected decimal string.
 * @param file     Source file of the check.
 * @param line     Source line of the check.
 */
static void expectDec(const BIGNUM *v, const char *expected, const char *file, int line) {
    char *s = BN_bn2dec(v);
    testing::ScopedTrace trace(file, line, "EXPECT_DEC");
    EXPECT_STREQ(s, expected);
    free(s);
}

#define EXPECT_DEC(V, S) expectDec((V), (S), __FILE__, __LINE__)

/**
 * Decimal parse and print must give the same string.
 */
TEST(MiniBN, DecimalRoundTrip) {
    BIGNUM *a = bn(kBink2E.p);
    EXPECT_DEC(a, kBink2E.p);
    BN_free(a);
}

/**
 * Modular add, subtract, multiply, square and inverse modulo the BINK 2E prime.
 */
TEST(MiniBN, ModularArithmetic) {
    BN_CTX *ctx = BN_CTX_new();
    BIGNUM *p = bn(kBink2E.p), *a = bn(kA), *b = bn(kB), *r = BN_new();

    BN_mod_add(r, a, b, p, ctx);
    EXPECT_DEC(r, "1111111110111111111011111111101111111110111111111011111111100");
    BN_mod_sub(r, a, b, p, ctx);
    EXPECT_DEC(r, "22604814143135632990679956684344311209819952803216271951608007323438336521942798481100395967699983288564509319339921");
    BN_mod_mul(r, a, b, p, ctx);
    EXPECT_DEC(r, "2263648948190874457346378513573928742681971015062680732294788595076601230578890150256291661548230798030427929116946");
    BN_mod_sqr(r, a, p, ctx);
    EXPECT_DEC(r, "5934020765420114777060757318616189589734684008242459258821566530071319784429665827833184832372518499057969092579666");
    BN_mod_inverse(r, a, p);
    EXPECT_DEC(r, "9324917312869619240947297604823421884356527659942806733435311180989593134547757189133816449173586741305292983569456");

    BN_free(p);
    BN_free(a);
    BN_free(b);
    BN_free(r);
    BN_CTX_free(ctx);
}

/**
 * The modular square root of a^2 must be a or p - a.
 */
TEST(MiniBN, ModularSqrt) {
    BN_CTX *ctx = BN_CTX_new();
    BIGNUM *p = bn(kBink2E.p), *a = bn(kA), *sq = BN_new(), *r = BN_new();

    BN_mod_sqr(sq, a, p, ctx);
    EXPECT_TRUE(BN_mod_sqrt(r, sq, p, ctx) != NULL);
    char *s = BN_bn2dec(r);
    EXPECT_TRUE(s && (strcmp(s, kA) == 0 ||
                    strcmp(s, "22604814143135632990679956684344311209819952803216271952348748066512410596250205888531136708443057362638816726747351") == 0));
    free(s);

    BN_free(p);
    BN_free(a);
    BN_free(sq);
    BN_free(r);
    BN_CTX_free(ctx);
}

/**
 * Word division gives the known quotient and remainder.
 */
TEST(MiniBN, DivWord) {
    BIGNUM *a = bn(kA);
    BN_ULONG rem = BN_div_word(a, 1000003);
    EXPECT_TRUE(rem == 392219);
    EXPECT_DEC(a, "123456418643089749631985671933107657466039947559058557");
    BN_free(a);
}

/**
 * Little-endian and big-endian byte conversions agree.
 */
TEST(MiniBN, ByteOrder) {
    unsigned char be[8] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};
    unsigned char le[8] = {0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01};
    unsigned char out[8];
    BIGNUM *x = BN_bin2bn(be, 8, NULL);
    BIGNUM *y = BN_lebin2bn(le, 8, NULL);
    EXPECT_TRUE(BN_ucmp(x, y) == 0);
    EXPECT_DEC(x, "72623859790382856");
    EXPECT_TRUE(BN_bn2lebinpad(x, out, 8) == 8);
    EXPECT_TRUE(memcmp(out, le, 8) == 0);
    BN_free(x);
    BN_free(y);
}

/**
 * For the BINK 2E generator G and order n: (a + b)G = aG + bG, and
 * (n + 1)G = G.
 */
TEST(MiniEC, GroupLaw) {
    BN_CTX *ctx = BN_CTX_new();
    BIGNUM *p = bn(kBink2E.p), *ca = bn(kBink2E.a), *cb = bn(kBink2E.b);
    BIGNUM *gx = bn(kBink2E.gx), *gy = bn(kBink2E.gy), *n = bn(kBink2E.n);
    BIGNUM *k1 = bn("1234567"), *k2 = bn("7654321"), *k3 = bn("8888888");
    BIGNUM *x1 = BN_new(), *y1 = BN_new(), *x2 = BN_new(), *y2 = BN_new();
    EC_GROUP *g = EC_GROUP_new_curve_GFp(p, ca, cb, ctx);
    EC_POINT *G = EC_POINT_new(g), *P = EC_POINT_new(g), *Q = EC_POINT_new(g), *R = EC_POINT_new(g);

    EC_POINT_set_affine_coordinates(g, G, gx, gy, ctx);
    EC_POINT_mul(g, P, NULL, G, k1, ctx);
    EC_POINT_mul(g, Q, NULL, G, k2, ctx);
    EC_POINT_add(g, P, P, Q, ctx);
    EC_POINT_mul(g, R, NULL, G, k3, ctx);
    EC_POINT_get_affine_coordinates(g, P, x1, y1, ctx);
    EC_POINT_get_affine_coordinates(g, R, x2, y2, ctx);
    EXPECT_TRUE(BN_ucmp(x1, x2) == 0 && BN_ucmp(y1, y2) == 0);
    EXPECT_TRUE(EC_POINT_is_on_curve(g, R, ctx) == 1);

    BN_add_word(n, 1);
    EC_POINT_mul(g, R, NULL, G, n, ctx);
    EC_POINT_get_affine_coordinates(g, R, x2, y2, ctx);
    EXPECT_TRUE(BN_ucmp(x2, gx) == 0 && BN_ucmp(y2, gy) == 0);

    EC_POINT_free(G);
    EC_POINT_free(P);
    EC_POINT_free(Q);
    EC_POINT_free(R);
    EC_GROUP_free(g);
    BN_free(p); BN_free(ca); BN_free(cb); BN_free(gx); BN_free(gy); BN_free(n);
    BN_free(k1); BN_free(k2); BN_free(k3);
    BN_free(x1); BN_free(y1); BN_free(x2); BN_free(y2);
    BN_CTX_free(ctx);
}

/**
 * SHA-1 of "abc" and of the empty string give the FIPS 180 test digests.
 */
TEST(MiniSHA1, KnownDigests) {
    static const unsigned char abc[20] = {0xa9, 0x99, 0x3e, 0x36, 0x47, 0x06, 0x81, 0x6a, 0xba, 0x3e,
                                          0x25, 0x71, 0x78, 0x50, 0xc2, 0x6c, 0x9c, 0xd0, 0xd8, 0x9d};
    static const unsigned char empty[20] = {0xda, 0x39, 0xa3, 0xee, 0x5e, 0x6b, 0x4b, 0x0d, 0x32, 0x55,
                                            0xbf, 0xef, 0x95, 0x60, 0x18, 0x90, 0xaf, 0xd8, 0x07, 0x09};
    unsigned char md[20];
    SHA1((const unsigned char *)"abc", 3, md);
    EXPECT_TRUE(memcmp(md, abc, 20) == 0);
    SHA1((const unsigned char *)"", 0, md);
    EXPECT_TRUE(memcmp(md, empty, 20) == 0);
}

/**
 * A deterministic xorshift32 source of test limbs. One limb in two is an
 * edge value (0, 1, 0x7FFFFFFF, 0x80000000 or 0xFFFFFFFF), so that the
 * correction and add-back steps of the long division occur.
 *
 * @param state The generator state. It must not be 0.
 * @return The next test limb.
 */
static u32 testLimb(u32 &state) {
    static const u32 kEdges[] = {0u, 1u, 0x7FFFFFFFu, 0x80000000u, 0xFFFFFFFFu};
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    if (state & 1u) {
        return kEdges[(state >> 1) % 5u];
    }
    return state;
}

/**
 * Make a BIGNUM from 32-bit limbs, least significant limb first.
 *
 * @param limbs The limbs.
 * @param count Number of limbs.
 * @return New BIGNUM. The caller frees it with BN_free.
 */
static BIGNUM *fromLimbs(const u32 *limbs, int count) {
    unsigned char bytes[4 * 96];
    for (int i = 0; i < count; i++) {
        bytes[4 * i] = (unsigned char)limbs[i];
        bytes[4 * i + 1] = (unsigned char)(limbs[i] >> 8);
        bytes[4 * i + 2] = (unsigned char)(limbs[i] >> 16);
        bytes[4 * i + 3] = (unsigned char)(limbs[i] >> 24);
    }
    return BN_lebin2bn(bytes, 4 * count, NULL);
}

/**
 * The long division of bn_mod, with the 16-bit, 32-bit and 64-bit limb paths:
 * for a = q * m + rem with rem < m, the remainder a mod m must be rem. The test makes a with limb arithmetic in
 * the test, so that the check does not use the division under test.
 */
TEST(MiniBN, ModLongDivision) {
    u32 state = 0x2545F491u;
    for (int iter = 0; iter < 4000; iter++) {
        u32 q[64] = {0}, m[20] = {0}, rem[20] = {0}, a[96] = {0};
        int mn = 1 + (int)(testLimb(state) % 18u);
        // One test in four has more than 72 limbs: the 32-bit division path
        // of 64-bit processors. The others use the 64-bit kernel there.
        int qn = 1 + (int)(testLimb(state) % ((iter & 3) == 0 ? 63u : 22u));
        for (int i = 0; i < mn; i++) {
            m[i] = testLimb(state);
        }
        if (m[mn - 1] == 0) {
            m[mn - 1] = 1u + (testLimb(state) & 0xFFFFu);
        }
        for (int i = 0; i < qn; i++) {
            q[i] = testLimb(state);
        }
        // rem < m: fewer limbs than m, or for one limb a value below m[0].
        if (mn > 1) {
            for (int i = 0; i < mn - 1; i++) {
                rem[i] = testLimb(state);
            }
        } else {
            rem[0] = testLimb(state) % m[0];
        }

        // a = q * m + rem, schoolbook.
        for (int i = 0; i < qn; i++) {
            u64 carry = 0;
            for (int j = 0; j < mn; j++) {
                u64 acc = (u64)q[i] * m[j] + a[i + j] + carry;
                a[i + j] = (u32)acc;
                carry = acc >> 32;
            }
            a[i + mn] = (u32)carry;
        }
        u64 carry = 0;
        for (int i = 0; i < qn + mn + 1; i++) {
            u64 acc = (u64)a[i] + rem[i < 20 ? i : 0] * (i < mn ? 1u : 0u) + carry;
            a[i] = (u32)acc;
            carry = acc >> 32;
        }

        // The 16-bit limb kernel of the 8086 build, called directly.
        if (qn + mn + 1 <= 72) {
            u32 got[20] = {0};
            umskt_bn_mod_limbs_mul16(got, a, qn + mn + 1, m, mn);
            for (int i = 0; i < mn; i++) {
                ASSERT_EQ(got[i], rem[i]) << "mul16 iteration " << iter << " limb " << i;
            }
        }

        BIGNUM *bm = fromLimbs(m, mn), *ba = fromLimbs(a, qn + mn + 1), *br = fromLimbs(rem, mn);
        BIGNUM *zero = BN_new(), *out = BN_new();
        ASSERT_TRUE(BN_mod_add(out, ba, zero, bm, NULL));
        EXPECT_EQ(BN_ucmp(out, br), 0) << "iteration " << iter;
        BN_free(bm);
        BN_free(ba);
        BN_free(br);
        BN_free(zero);
        BN_free(out);
    }
}

/**
 * Every limb multiplication kernel of this build must give the same
 * product as the portable kernel, for all sizes up to 40 limbs.
 */
TEST(MiniBN, KernelsAgree) {
    u32 state = 0x1B873593u;
    for (int an = 1; an <= 40; an++) {
        for (int bn = 1; bn <= 40; bn += 3) {
            u32 a[40], b[40], want[81], got[81];
            for (int i = 0; i < an; i++) {
                a[i] = testLimb(state);
            }
            for (int i = 0; i < bn; i++) {
                b[i] = testLimb(state);
            }
            umskt_bn_mul_limbs_scalar(want, a, an, b, bn);
            umskt_bn_mul_limbs_mul16(got, a, an, b, bn);
            for (int i = 0; i < an + bn + 1; i++) {
                ASSERT_EQ(got[i], want[i]) << "mul16 " << an << "x" << bn << " limb " << i;
            }
#if UMSKT_NATIVE_MUL128
            umskt_bn_mul_limbs_mul64(got, a, an, b, bn);
            for (int i = 0; i < an + bn + 1; i++) {
                ASSERT_EQ(got[i], want[i]) << "mul64 " << an << "x" << bn << " limb " << i;
            }
#endif
            (void)got;
        }
    }
}

/**
 * The Montgomery kernel with 16-bit limbs must give the same result as the
 * portable kernel with 32-bit limbs, for all sizes up to 32 limbs.
 */
TEST(MiniBN, MontKernelsAgree) {
    u32 state = 0x68E31DA4u;
    for (int nw = 1; nw <= 32; nw++) {
        for (int iter = 0; iter < 20; iter++) {
            u32 n[32], a[32], b[32], want[32], got[32];
            for (int i = 0; i < nw; i++) {
                n[i] = testLimb(state);
            }
            n[0] |= 1u;
            if (n[nw - 1] == 0) {
                n[nw - 1] = 1u;
            }
            // a and b must be less than n: use one limb less, or for one limb a value below n.
            for (int i = 0; i < nw; i++) {
                a[i] = i < nw - 1 ? testLimb(state) : (nw == 1 ? testLimb(state) % n[0] : 0);
                b[i] = i < nw - 1 ? testLimb(state) : (nw == 1 ? testLimb(state) % n[0] : 0);
            }
            u32 inv = n[0];
            for (int k = 0; k < 5; k++) {
                inv *= 2u - n[0] * inv;
            }
            u32 n0 = 0u - inv;
            umskt_mont_mul_scalar(want, a, b, n, n0, nw);
            umskt_mont_mul_mul16(got, a, b, n, n0, nw);
            for (int i = 0; i < nw; i++) {
                ASSERT_EQ(got[i], want[i]) << "nw " << nw << " iteration " << iter << " limb " << i;
            }
        }
    }
}

/**
 * The stack paths of BN_mod_add, BN_mod_sub and BN_mod_mul_word (reduced
 * inputs) must agree with the general paths (unreduced or negative inputs).
 */
TEST(MiniBN, ModularFastPathsAgree) {
    u32 state = 0x68E31DA4u;
    for (int iter = 0; iter < 3000; iter++) {
        u32 ml[18], al[18], bl[18];
        int mn = 1 + (int)(testLimb(state) % 17u);
        for (int i = 0; i < mn; i++) {
            ml[i] = testLimb(state);
            al[i] = testLimb(state);
            bl[i] = testLimb(state);
        }
        ml[mn - 1] |= 0x80000000u >> (testLimb(state) % 31u);
        BIGNUM *m = fromLimbs(ml, mn), *a = fromLimbs(al, mn), *b = fromLimbs(bl, mn);
        BIGNUM *zero = BN_new(), *t = BN_new(), *fast = BN_new(), *slow = BN_new(), *w = BN_new();
        // Reduce a and b first: then the fast paths apply.
        ASSERT_TRUE(BN_mod_add(a, a, zero, m, NULL) && BN_mod_add(b, b, zero, m, NULL));

        ASSERT_TRUE(BN_mod_add(fast, a, b, m, NULL));
        ASSERT_TRUE(BN_add(t, a, b) && BN_mod_add(slow, t, zero, m, NULL));
        EXPECT_EQ(BN_ucmp(fast, slow), 0) << "add " << iter;

        ASSERT_TRUE(BN_mod_sub(fast, a, b, m, NULL));
        ASSERT_TRUE(BN_sub(t, a, b) && BN_mod_add(slow, t, zero, m, NULL));
        EXPECT_EQ(BN_ucmp(fast, slow), 0) << "sub " << iter;

        BN_ULONG word = (BN_ULONG)(testLimb(state) | 1u);
        ASSERT_TRUE(BN_mod_mul_word(fast, a, word, m));
        ASSERT_TRUE(BN_set_word(w, word) && BN_mod_mul(slow, a, w, m, NULL));
        EXPECT_EQ(BN_ucmp(fast, slow), 0) << "mul_word " << iter;

        BN_free(m);
        BN_free(a);
        BN_free(b);
        BN_free(zero);
        BN_free(t);
        BN_free(fast);
        BN_free(slow);
        BN_free(w);
    }
}

#include "crypto/wide_mul.h"

/**
 * The 16-bit parts multiplication of the 8086 build must agree with the
 * 64-bit multiplication of the compiler.
 */
TEST(WideMul, Mul32x32PartsAgree) {
    u32 state = 0x2C1B3C6Du;
    const u32 edges[] = {0u, 1u, 0xFFFFu, 0x10000u, 0xFFFFFFFFu, 0x80000000u};
    for (u32 a : edges) {
        for (u32 b : edges) {
            ASSERT_EQ(umskt::mul32x32_parts(a, b), (u64)a * b) << a << " * " << b;
        }
    }
    for (int iter = 0; iter < 20000; iter++) {
        u32 a = testLimb(state), b = testLimb(state);
        ASSERT_EQ(umskt::mul32x32_parts(a, b), (u64)a * b) << "iteration " << iter;
    }
}

#if defined(__SIZEOF_INT128__)
/**
 * mul128 and div128 of wide_mul.h must agree with the 128-bit integers of
 * the compiler. On ARM64 this tests the portable division (divlu). The
 * test uses only 128-bit multiplication, so it links with the MSVC runtime.
 */
TEST(WideMul, AgreesWithInt128) {
    u32 state = 0x3C6EF372u;
    for (int iter = 0; iter < 20000; iter++) {
        u64 a = (u64)testLimb(state) << 32 | testLimb(state);
        u64 b = (u64)testLimb(state) << 32 | testLimb(state);
        u64 hi;
        u64 lo = umskt::mul128(a, b, &hi);
        u128 want = (u128)a * b;
        ASSERT_EQ(lo, (u64)want);
        ASSERT_EQ(hi, (u64)(want >> 64));

        u64 d = b ? b : 1;
        u64 h = a % d;
        u64 rem;
        u64 q = umskt::div128(h, lo, d, &rem);
        // Check q * d + rem == n and rem < d. These define the quotient and
        // the remainder. The test does not divide u128 values: clang-cl
        // calls __udivti3 for that, and the MSVC runtime does not have it.
        u128 n = ((u128)h << 64) | lo;
        ASSERT_LT(rem, d) << "iteration " << iter;
        ASSERT_TRUE((u128)q * d + rem == n) << "iteration " << iter;
    }
}
#endif
