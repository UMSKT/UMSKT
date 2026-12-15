/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * BN kernels with 64-bit limbs, for processors with a 64 x 64 = 128 bit
 * multiplication (UMSKT_NATIVE_MUL128). The interface uses the 32-bit limbs
 * of BIGNUM: the kernels join two 32-bit limbs into one 64-bit limb with
 * shifts, so the result is the same on little-endian and big-endian
 * processors.
 *
 * With 64-bit limbs a 384-bit product needs 36 multiplications, not 144,
 * and a long division needs half the steps.
 */

#include "bn_kernels.h"
#include "wide_mul.h"

#if UMSKT_NATIVE_MUL128

/** The most 64-bit limbs of a dividend (BN_MOD_STACK_LIMBS 32-bit limbs). */
#define MUL64_MAX_LIMBS 40

// bn_mod_limbs in mini_bn.cpp gives at most BN_MOD_STACK_LIMBS (72) 32-bit limbs.
static_assert(2 * MUL64_MAX_LIMBS >= 72 + 2, "MUL64_MAX_LIMBS is too small");

/**
 * Join 32-bit limbs into 64-bit limbs.
 *
 * @param dst Receives (n + 1) / 2 limbs.
 * @param src The 32-bit limbs, least significant first.
 * @param n The number of 32-bit limbs.
 * @return The number of 64-bit limbs.
 */
static int pack64(uint64_t *dst, const uint32_t *src, int n) {
    int i;
    int n64 = (n + 1) / 2;
    for (i = 0; i < n / 2; i++) {
        dst[i] = (uint64_t)src[2 * i] | (uint64_t)src[2 * i + 1] << 32;
    }
    if (n & 1) {
        dst[n / 2] = src[n - 1];
    }
    return n64;
}

/**
 * Split 64-bit limbs into 32-bit limbs.
 *
 * @param dst Receives n 32-bit limbs.
 * @param src The 64-bit limbs.
 * @param n The number of 32-bit limbs to write.
 */
static void unpack64(uint32_t *dst, const uint64_t *src, int n) {
    int i;
    for (i = 0; i < n; i++) {
        dst[i] = (uint32_t)(src[i / 2] >> (32 * (i & 1)));
    }
}

/**
 * Find the reciprocal of a normalized divisor for div2by1:
 * v = floor((2^128 - 1) / d) - 2^64.
 *
 * The function does one 128 / 64 bit division. Each long division calls
 * it one time; the steps of the division then use only multiplications.
 *
 * @param d The divisor. Its top bit must be set.
 * @return The reciprocal v.
 */
static uint64_t reciprocal(uint64_t d) {
    uint64_t rem;
    // 2^128 - 1 - 2^64 * d = (~d) * 2^64 + (2^64 - 1), and ~d < d.
    return umskt::div128(~d, ~(uint64_t)0, d, &rem);
}

/**
 * Divide a 128-bit number by a normalized 64-bit divisor with its
 * reciprocal (Moeller and Granlund, "Improved division by invariant
 * integers", algorithm 4). There is no division instruction: this is
 * faster on x86-64, and much faster on processors with no 128 / 64 bit
 * division (ARM64, PowerPC64), where the compiler calls a library function.
 *
 * @param u1 The upper 64 bits of the dividend. It must be less than d.
 * @param u0 The lower 64 bits of the dividend.
 * @param d The divisor. Its top bit must be set.
 * @param v The reciprocal of d from reciprocal().
 * @param rem Receives the remainder.
 * @return The quotient.
 */
static inline uint64_t div2by1(uint64_t u1, uint64_t u0, uint64_t d, uint64_t v, uint64_t *rem) {
    uint64_t q1;
    uint64_t q0 = umskt::mul128(v, u1, &q1);
    q0 += u0;
    q1 += u1 + (q0 < u0);
    q1++;
    uint64_t r = u0 - q1 * d;
    if (r > q0) {
        q1--;
        r += d;
    }
    if (r >= d) {
        q1++;
        r -= d;
    }
    *rem = r;
    return q1;
}

/**
 * Multiply two unsigned numbers: r = a * b, with 64-bit limbs inside.
 *
 * Same contract as umskt_bn_mul_limbs_scalar: r receives an + bn + 1
 * 32-bit limbs and must not overlap a or b. an and bn must be at most
 * 2 * MUL64_MAX_LIMBS; larger values use the scalar kernel.
 *
 * @param r Receives the product.
 * @param a The first factor, an limbs.
 * @param an The number of limbs in a.
 * @param b The second factor, bn limbs.
 * @param bn The number of limbs in b.
 */
extern "C" void umskt_bn_mul_limbs_mul64(uint32_t *r, const uint32_t *a, int an, const uint32_t *b, int bn) {
    uint64_t a64[MUL64_MAX_LIMBS], b64[MUL64_MAX_LIMBS], r64[2 * MUL64_MAX_LIMBS + 1];
    int i;
    int j;
    if (an > 2 * MUL64_MAX_LIMBS || bn > 2 * MUL64_MAX_LIMBS) {
        umskt_bn_mul_limbs_scalar(r, a, an, b, bn);
        return;
    }
    int an64 = pack64(a64, a, an);
    int bn64 = pack64(b64, b, bn);
    for (i = 0; i < an64 + bn64 + 1; i++) {
        r64[i] = 0;
    }
    for (i = 0; i < an64; i++) {
        uint64_t carry = 0;
        for (j = 0; j < bn64; j++) {
            uint64_t hi;
            uint64_t lo = umskt::mul128(a64[i], b64[j], &hi);
            lo += carry;
            hi += lo < carry;
            uint64_t sum = r64[i + j] + lo;
            hi += sum < lo;
            r64[i + j] = sum;
            carry = hi;
        }
        r64[i + bn64] = carry;
    }
    unpack64(r, r64, an + bn + 1);
}

/**
 * Find the remainder r = a mod m, with 64-bit limbs inside (Knuth,
 * TAOCP vol. 2, 4.3.1, algorithm D).
 *
 * @param r Receives n 32-bit limbs of the remainder. r can be a.
 * @param a The dividend, len 32-bit limbs.
 * @param len The number of limbs in a. It must be at most 2 * MUL64_MAX_LIMBS - 2.
 * @param m The divisor, n 32-bit limbs. The top limb must not be 0.
 * @param n The number of limbs in m. It must be 1 or more and at most len.
 */
extern "C" void umskt_bn_mod_limbs_mul64(uint32_t *r, const uint32_t *a, int len, const uint32_t *m, int n) {
    uint64_t un[MUL64_MAX_LIMBS + 1], vn[MUL64_MAX_LIMBS], u64[MUL64_MAX_LIMBS];
    int i;
    int j;
    int len64 = pack64(u64, a, len);
    int n64 = pack64(vn, m, n);
    while (len64 > 0 && u64[len64 - 1] == 0) {
        len64--;
    }

    // One 64-bit divisor limb: one 128 / 64 bit division for each limb.
    if (n64 == 1) {
        uint64_t rem = 0;
        int s = umskt::clz64(vn[0]);
        uint64_t d = vn[0] << s;
        uint64_t v = reciprocal(d);
        for (i = len64 - 1; i >= 0; i--) {
            uint64_t hi = s ? (rem << s) | (u64[i] >> (64 - s)) : rem;
            uint64_t lo = u64[i] << s;
            // rem < vn[0], so hi < d: the quotient fits in 64 bits.
            div2by1(hi, lo, d, v, &rem);
            rem >>= s;
        }
        for (i = 0; i < n; i++) {
            r[i] = (uint32_t)(rem >> (32 * i));
        }
        return;
    }
    if (len64 < n64) {
        for (i = 0; i < n; i++) {
            r[i] = (uint32_t)(i / 2 < len64 ? u64[i / 2] >> (32 * (i & 1)) : 0);
        }
        return;
    }

    // D1: normalize, so that the top bit of the divisor is set.
    int s = umskt::clz64(vn[n64 - 1]);
    if (s) {
        for (i = n64 - 1; i > 0; i--) {
            vn[i] = (vn[i] << s) | (vn[i - 1] >> (64 - s));
        }
        vn[0] <<= s;
        un[len64] = u64[len64 - 1] >> (64 - s);
        for (i = len64 - 1; i > 0; i--) {
            un[i] = (u64[i] << s) | (u64[i - 1] >> (64 - s));
        }
        un[0] = u64[0] << s;
    } else {
        for (i = 0; i < len64; i++) {
            un[i] = u64[i];
        }
        un[len64] = 0;
    }

    const uint64_t d1 = vn[n64 - 1];
    const uint64_t d0 = vn[n64 - 2];
    const uint64_t v1 = reciprocal(d1);
    for (j = len64 - n64; j >= 0; j--) {
        // D3: estimate the quotient limb from the top two limbs.
        uint64_t qhat;
        uint64_t rhat;
        int rhatOverflow = 0;
        if (un[j + n64] >= d1) {
            qhat = ~(uint64_t)0;
            rhat = un[j + n64 - 1] + d1;
            rhatOverflow = rhat < d1;
        } else {
            qhat = div2by1(un[j + n64], un[j + n64 - 1], d1, v1, &rhat);
        }
        while (!rhatOverflow) {
            uint64_t phi;
            uint64_t plo = umskt::mul128(qhat, d0, &phi);
            if (phi < rhat || (phi == rhat && plo <= un[j + n64 - 2])) {
                break;
            }
            qhat--;
            rhat += d1;
            rhatOverflow = rhat < d1;
        }

        // D4: multiply and subtract.
        uint64_t carry = 0;
        uint64_t borrow = 0;
        for (i = 0; i < n64; i++) {
            uint64_t hi;
            uint64_t lo = umskt::mul128(qhat, vn[i], &hi);
            lo += carry;
            hi += lo < carry;
            carry = hi;
            uint64_t u = un[i + j];
            uint64_t t = u - lo;
            uint64_t b1 = u < lo;
            uint64_t t2 = t - borrow;
            uint64_t b2 = t < borrow;
            un[i + j] = t2;
            borrow = b1 | b2;
        }
        uint64_t u = un[j + n64];
        uint64_t t = u - carry;
        uint64_t b1 = u < carry;
        uint64_t t2 = t - borrow;
        uint64_t b2 = t < borrow;
        un[j + n64] = t2;

        // D6: add back if the estimate was 1 too large (rare).
        if (b1 | b2) {
            uint64_t c = 0;
            for (i = 0; i < n64; i++) {
                uint64_t sum = un[i + j] + c;
                uint64_t c1 = sum < c;
                sum += vn[i];
                c = c1 | (sum < vn[i]);
                un[i + j] = sum;
            }
            un[j + n64] += c;
        }
    }

    // D8: the remainder is un[0..n64-1], shifted back.
    if (s) {
        for (i = 0; i < n64 - 1; i++) {
            un[i] = (un[i] >> s) | (un[i + 1] << (64 - s));
        }
        un[n64 - 1] >>= s;
    }
    unpack64(r, un, n);
}

#endif
