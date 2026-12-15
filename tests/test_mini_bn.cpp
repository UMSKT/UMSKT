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
