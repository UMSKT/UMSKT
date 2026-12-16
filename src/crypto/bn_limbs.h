/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Limb arithmetic templates for the BN kernels. One template gives the
 * schoolbook multiplication, the long division (remainder) and the
 * Montgomery multiplication for each limb width:
 *
 *   u16  16-bit processors (8086). One MUL instruction for each limb pair.
 *   u32  32-bit processors, and the portable and SIMD kernels.
 *   u64  64-bit processors with a 64 x 64 = 128 bit multiplication.
 *
 * The BIGNUM interface always uses 32-bit limbs. The wrappers pack the
 * 32-bit limbs into the kernel limb width with shifts, so that the result
 * is the same on little-endian and big-endian processors.
 *
 * All the code is in an anonymous namespace. Each source file that
 * includes this header gets its own copy, so the SSE2 and AVX2 kernel
 * files can compile the same template with different processor flags.
 */

#ifndef UMSKT_BN_LIMBS_H
#define UMSKT_BN_LIMBS_H

#include "../stdint_short.h"
#include "wide_mul.h"

// UMSKT_I86_ROWS is 1 where bn_kernels_mul16.cpp has the 8086 assembly
// rows below: clang, with far code and far data (large and huge models).
#if UMSKT_LIMB16 && defined(__clang__) && (defined(_M_I86LM) || defined(_M_I86HM))
#define UMSKT_I86_ROWS 1
extern "C" {
/**
 * Multiply and accumulate one row, in 8086 assembly: r[j] += a * b[j] + carry.
 *
 * @param r The accumulator, n limbs.
 * @param b The limbs to multiply, n limbs.
 * @param n The number of limbs. It can be 0.
 * @param a The factor.
 * @return The carry out of the row.
 */
u16 umskt_mac_row16(u16 *r, const u16 *b, int n, u16 a);
/**
 * Multiply and subtract one row, in 8086 assembly: u[j] -= q * v[j] + carry.
 *
 * @param u The dividend limbs, n limbs.
 * @param v The divisor limbs, n limbs.
 * @param n The number of limbs. It can be 0.
 * @param q The quotient limb.
 * @return The carry (with the borrow) to subtract from u[n].
 */
u16 umskt_msub_row16(u16 *u, const u16 *v, int n, u16 q);
}
#else
#define UMSKT_I86_ROWS 0
#endif

namespace {
namespace bnlimbs {

/** The most 32-bit limbs that the packing wrappers accept for one number. */
constexpr int kMaxU32Limbs = 80;

/**
 * Limb operations for one limb width. Each specialization gives:
 *   kBits                   The number of bits in a limb.
 *   mac(a, b, c, d, &hi)    a * b + c + d as two limbs (it cannot overflow).
 *   mul(a, b, &hi)          a * b as two limbs.
 *   msub(u, q, v, &carry)   u - q * v - carry as one limb. carry receives
 *                           the limb to subtract from the next limb.
 *   clz(x)                  The leading zero bits of a nonzero limb.
 *   reciprocal(d)           floor((B^2 - 1) / d) - B, for a normalized d.
 * B is 2^kBits.
 */
template <class L> struct LimbOps;

/** Limb operations with 16-bit limbs. All products fit in 32 bits. */
template <> struct LimbOps<u16> {
    static constexpr int kBits = 16;

    /**
     * Multiply and add: a * b + c + d.
     *
     * @param a The first factor.
     * @param b The second factor.
     * @param c The first addend.
     * @param d The second addend.
     * @param hi Receives the upper limb.
     * @return The lower limb.
     */
    static inline u16 mac(u16 a, u16 b, u16 c, u16 d, u16 *hi) {
        u32 p = (u32)a * b + c + d;
        *hi = (u16)(p >> 16);
        return (u16)p;
    }

    /**
     * Multiply two limbs.
     *
     * @param a The first factor.
     * @param b The second factor.
     * @param hi Receives the upper limb.
     * @return The lower limb.
     */
    static inline u16 mul(u16 a, u16 b, u16 *hi) {
        u32 p = (u32)a * b;
        *hi = (u16)(p >> 16);
        return (u16)p;
    }

    /**
     * Multiply and subtract: u - q * v - carry, for the long division.
     *
     * @param u The limb of the dividend.
     * @param q The quotient limb.
     * @param v The limb of the divisor.
     * @param carry The limb to subtract. Receives the limb to subtract from
     *              the next limb of the dividend.
     * @return The new limb of the dividend.
     */
    static inline u16 msub(u16 u, u16 q, u16 v, u16 *carry) {
        u16 hi;
        u16 lo = mac(q, v, *carry, 0, &hi);
        *carry = (u16)(hi + (u < lo));
        return (u16)(u - lo);
    }

    /**
     * Count the leading zero bits.
     *
     * @param x The limb. It must not be 0.
     * @return The number of zero bits above the highest set bit (0 to 15).
     */
    static inline int clz(u16 x) {
        int n = 0;
        if ((x & 0xFF00u) == 0) { n += 8; x = (u16)(x << 8); }
        if ((x & 0xF000u) == 0) { n += 4; x = (u16)(x << 4); }
        if ((x & 0xC000u) == 0) { n += 2; x = (u16)(x << 2); }
        if ((x & 0x8000u) == 0) { n += 1; }
        return n;
    }

    /**
     * Find the reciprocal of a normalized divisor for div2by1.
     *
     * @param d The divisor. Its top bit must be set.
     * @return floor((2^32 - 1) / d) - 2^16.
     */
    static inline u16 reciprocal(u16 d) {
        return (u16)(0xFFFFFFFFu / d - 0x10000u);
    }
};

/**
 * Multiply two 32-bit limbs with a 64-bit product. 16-bit processors use
 * umskt::mul32x32. Other processors use the compiler multiplication here,
 * so that the SSE2 and AVX2 kernel files do not emit an out-of-line copy
 * of an inline function of wide_mul.h with their processor flags.
 *
 * @param a The first factor.
 * @param b The second factor.
 * @return The product.
 */
inline u64 wide32(u32 a, u32 b) {
#if UMSKT_LIMB16
    return umskt::mul32x32(a, b);
#else
    return (u64)a * b;
#endif
}

/** Limb operations with 32-bit limbs. */
template <> struct LimbOps<u32> {
    static constexpr int kBits = 32;

    /** See LimbOps<u16>::mac. */
    static inline u32 mac(u32 a, u32 b, u32 c, u32 d, u32 *hi) {
        u64 p = wide32(a, b) + c + d;
        *hi = (u32)(p >> 32);
        return (u32)p;
    }

    /** See LimbOps<u16>::mul. */
    static inline u32 mul(u32 a, u32 b, u32 *hi) {
        u64 p = wide32(a, b);
        *hi = (u32)(p >> 32);
        return (u32)p;
    }

    /** See LimbOps<u16>::msub. */
    static inline u32 msub(u32 u, u32 q, u32 v, u32 *carry) {
        u32 hi;
        u32 lo = mac(q, v, *carry, 0, &hi);
        *carry = hi + (u < lo);
        return u - lo;
    }

    /** See LimbOps<u16>::clz. The result is 0 to 31. */
    static inline int clz(u32 x) {
        int n = 0;
        if ((x & 0xFFFF0000u) == 0) { n += 16; x <<= 16; }
        if ((x & 0xFF000000u) == 0) { n += 8; x <<= 8; }
        if ((x & 0xF0000000u) == 0) { n += 4; x <<= 4; }
        if ((x & 0xC0000000u) == 0) { n += 2; x <<= 2; }
        if ((x & 0x80000000u) == 0) { n += 1; }
        return n;
    }

    /** See LimbOps<u16>::reciprocal. The result is floor((2^64 - 1) / d) - 2^32. */
    static inline u32 reciprocal(u32 d) {
        return (u32)(~(u64)0 / d - 0x100000000ull);
    }
};

/** Limb operations with 64-bit limbs. The products use umskt::mul128. */
template <> struct LimbOps<u64> {
    static constexpr int kBits = 64;

    /** See LimbOps<u16>::mac. */
    static inline u64 mac(u64 a, u64 b, u64 c, u64 d, u64 *hi) {
        u64 h;
        u64 lo = umskt::mul128(a, b, &h);
        lo += c;
        h += lo < c;
        lo += d;
        h += lo < d;
        *hi = h;
        return lo;
    }

    /** See LimbOps<u16>::mul. */
    static inline u64 mul(u64 a, u64 b, u64 *hi) {
        return umskt::mul128(a, b, hi);
    }

    /** See LimbOps<u16>::msub. */
    static inline u64 msub(u64 u, u64 q, u64 v, u64 *carry) {
        u64 hi;
        u64 lo = mac(q, v, *carry, 0, &hi);
        *carry = hi + (u < lo);
        return u - lo;
    }

    /** See LimbOps<u16>::clz. The result is 0 to 63. */
    static inline int clz(u64 x) {
        return umskt::clz64(x);
    }

    /**
     * See LimbOps<u16>::reciprocal. The function does one 128 / 64 bit
     * division: 2^128 - 1 - 2^64 * d = (~d) * 2^64 + (2^64 - 1), and ~d < d.
     */
    static inline u64 reciprocal(u64 d) {
        u64 rem;
        return umskt::div128(~d, ~(u64)0, d, &rem);
    }
};

/**
 * Divide a two-limb number by a normalized limb with its reciprocal
 * (Moeller and Granlund, "Improved division by invariant integers",
 * algorithm 4). The function uses only multiplications: each long division
 * does one division, in LimbOps<L>::reciprocal.
 *
 * @param u1 The upper limb of the dividend. It must be less than d.
 * @param u0 The lower limb of the dividend.
 * @param d The divisor. Its top bit must be set.
 * @param v The reciprocal of d.
 * @param rem Receives the remainder.
 * @return The quotient.
 */
template <class L> inline L div2by1(L u1, L u0, L d, L v, L *rem) {
    using Ops = LimbOps<L>;
    L q1;
    L q0 = Ops::mul(v, u1, &q1);
    q0 = (L)(q0 + u0);
    q1 = (L)(q1 + u1 + (L)(q0 < u0) + 1u);
    L unused;
    L r = (L)(u0 - Ops::mul(q1, d, &unused));
    if (r > q0) {
        q1 = (L)(q1 - 1u);
        r = (L)(r + d);
    }
    if (r >= d) {
        q1 = (L)(q1 + 1u);
        r = (L)(r - d);
    }
    *rem = r;
    return q1;
}

/**
 * Multiply two numbers: r = a * b (schoolbook).
 *
 * @param r Receives an + bn limbs. It must not overlap a or b.
 * @param a The first factor, an limbs, least significant first.
 * @param an The number of limbs in a.
 * @param b The second factor, bn limbs.
 * @param bn The number of limbs in b.
 */
template <class L> inline void mul_core(L *r, const L *a, int an, const L *b, int bn) {
    int i;
    int j;
    for (i = 0; i < an + bn; i++) {
        r[i] = 0;
    }
    for (i = 0; i < an; i++) {
#if UMSKT_I86_ROWS
        if constexpr (sizeof(L) == 2) {
            r[i + bn] = umskt_mac_row16(r + i, b, bn, a[i]);
            continue;
        }
#endif
        L carry = 0;
        const L ai = a[i];
        for (j = 0; j < bn; j++) {
            r[i + j] = LimbOps<L>::mac(ai, b[j], r[i + j], carry, &carry);
        }
        r[i + bn] = carry;
    }
}

/**
 * Find the remainder a mod m with long division (Knuth, TAOCP vol. 2,
 * 4.3.1, algorithm D). Each step finds one quotient limb with div2by1.
 *
 * @param un Work buffer of len + 1 limbs. Receives the remainder in its
 *           lower n limbs.
 * @param vn Work buffer of n limbs.
 * @param a The dividend, len limbs. The top limb must not be 0. a can be un.
 * @param len The number of limbs in a. It must be n or more.
 * @param m The divisor, n limbs. The top limb must not be 0. m can be vn.
 * @param n The number of limbs in m. It must be 1 or more.
 */
template <class L> inline void mod_core(L *un, L *vn, const L *a, int len, const L *m, int n) {
    using Ops = LimbOps<L>;
    constexpr int kBits = Ops::kBits;
    int i;
    int j;

    // D1: normalize, so that the top bit of the divisor is set.
    const int s = Ops::clz(m[n - 1]);
    if (s) {
        for (i = n - 1; i > 0; i--) {
            vn[i] = (L)((L)(m[i] << s) | (L)(m[i - 1] >> (kBits - s)));
        }
        vn[0] = (L)(m[0] << s);
        un[len] = (L)(a[len - 1] >> (kBits - s));
        for (i = len - 1; i > 0; i--) {
            un[i] = (L)((L)(a[i] << s) | (L)(a[i - 1] >> (kBits - s)));
        }
        un[0] = (L)(a[0] << s);
    } else {
        if (vn != m) {
            for (i = 0; i < n; i++) {
                vn[i] = m[i];
            }
        }
        if (un != a) {
            for (i = 0; i < len; i++) {
                un[i] = a[i];
            }
        }
        un[len] = 0;
    }

    const L d1 = vn[n - 1];
    const L v1 = Ops::reciprocal(d1);

    // One-limb divisor: one div2by1 for each limb. un[len] < d1 after D1.
    if (n == 1) {
        L rem = un[len];
        for (i = len - 1; i >= 0; i--) {
            div2by1<L>(rem, un[i], d1, v1, &rem);
        }
        un[0] = (L)(rem >> s);
        return;
    }

    const L d0 = vn[n - 2];
    for (j = len - n; j >= 0; j--) {
        // D3: estimate the quotient limb from the top two limbs.
        L qhat;
        L rhat;
        int rhatOverflow = 0;
        if (un[j + n] >= d1) {
            qhat = (L)~(L)0;
            rhat = (L)(un[j + n - 1] + d1);
            rhatOverflow = rhat < d1;
        } else {
            qhat = div2by1<L>(un[j + n], un[j + n - 1], d1, v1, &rhat);
        }
        while (!rhatOverflow) {
            L phi;
            L plo = Ops::mul(qhat, d0, &phi);
            if (phi < rhat || (phi == rhat && plo <= un[j + n - 2])) {
                break;
            }
            qhat = (L)(qhat - 1u);
            rhat = (L)(rhat + d1);
            rhatOverflow = rhat < d1;
        }

        // D4: multiply and subtract. q * v + carry < B^2 - B + 1, so the
        // carry with the borrow fits in one limb.
        L carry = 0;
#if UMSKT_I86_ROWS
        if constexpr (sizeof(L) == 2) {
            carry = umskt_msub_row16(un + j, vn, n, qhat);
        } else
#endif
        {
            for (i = 0; i < n; i++) {
                un[i + j] = Ops::msub(un[i + j], qhat, vn[i], &carry);
            }
        }
        L u = un[j + n];
        un[j + n] = (L)(u - carry);

        // D6: add back if the estimate was 1 too large (rare).
        if (u < carry) {
            L c = 0;
            for (i = 0; i < n; i++) {
                L sum = (L)(un[i + j] + c);
                L c1 = (L)(sum < c);
                sum = (L)(sum + vn[i]);
                c = (L)(c1 | (L)(sum < vn[i]));
                un[i + j] = sum;
            }
            un[j + n] = (L)(un[j + n] + c);
        }
    }

    // D8: the remainder is un[0..n-1], shifted back.
    if (s) {
        for (i = 0; i < n - 1; i++) {
            un[i] = (L)((L)(un[i] >> s) | (L)(un[i + 1] << (kBits - s)));
        }
        un[n - 1] = (L)(un[n - 1] >> s);
    }
}

/**
 * Montgomery multiplication: r = a * b * R^-1 mod n, with R = 2^(kBits * nl)
 * (coarsely integrated operand scanning).
 *
 * @param r Receives nl limbs of the result, less than n. r can be a or b.
 * @param a The first factor, nl limbs, less than n.
 * @param b The second factor, nl limbs, less than n.
 * @param n The odd modulus, nl limbs.
 * @param n0 The value -n^-1 mod 2^kBits.
 * @param nl The number of limbs. It must be 64 or less.
 */
template <class L> inline void mont_core(L *r, const L *a, const L *b, const L *n, L n0, int nl) {
    using Ops = LimbOps<L>;
    L tmp[66];
    int i;
    int j;
    for (i = 0; i < nl + 2; i++) {
        tmp[i] = 0;
    }
    for (i = 0; i < nl; i++) {
        L carry = 0;
        const L bi = b[i];
        for (j = 0; j < nl; j++) {
            tmp[j] = Ops::mac(a[j], bi, tmp[j], carry, &carry);
        }
        L s = (L)(tmp[nl] + carry);
        tmp[nl + 1] = (L)(s < carry);
        tmp[nl] = s;

        const L m = Ops::mul(tmp[0], n0, &carry);
        carry = 0;
        Ops::mac(m, n[0], tmp[0], 0, &carry);
        for (j = 1; j < nl; j++) {
            tmp[j - 1] = Ops::mac(m, n[j], tmp[j], carry, &carry);
        }
        s = (L)(tmp[nl] + carry);
        tmp[nl - 1] = s;
        tmp[nl] = (L)(tmp[nl + 1] + (L)(s < carry));
        tmp[nl + 1] = 0;
    }

    // The result is less than 2n: subtract n one time if it is n or more.
    int ge = tmp[nl] != 0;
    if (!ge) {
        ge = 1;
        for (i = nl - 1; i >= 0; i--) {
            if (tmp[i] != n[i]) {
                ge = tmp[i] > n[i];
                break;
            }
        }
    }
    if (ge) {
        L borrow = 0;
        for (i = 0; i < nl; i++) {
            L t = (L)(tmp[i] - n[i]);
            L b1 = (L)(tmp[i] < n[i]);
            r[i] = (L)(t - borrow);
            borrow = (L)(b1 | (L)(t < borrow));
        }
    } else {
        for (i = 0; i < nl; i++) {
            r[i] = tmp[i];
        }
    }
}

/** The number of L limbs that hold n 32-bit limbs. */
template <class L> constexpr int limbs_for(int n) {
    return sizeof(L) == 8 ? (n + 1) / 2 : sizeof(L) == 2 ? 2 * n : n;
}

/** The most L limbs that the packing wrappers keep on the stack for one number. */
template <class L> constexpr int kMaxLimbs = limbs_for<L>(kMaxU32Limbs);

/**
 * Convert 32-bit limbs into L limbs.
 *
 * @param dst Receives limbs_for<L>(n) limbs.
 * @param src The 32-bit limbs, least significant first.
 * @param n The number of 32-bit limbs.
 * @return The number of L limbs, without zero limbs at the top.
 */
template <class L> inline int pack(L *dst, const u32 *src, int n) {
    int i;
    int count = limbs_for<L>(n);
    if constexpr (sizeof(L) == 8) {
        for (i = 0; i < n / 2; i++) {
            dst[i] = (u64)src[2 * i] | (u64)src[2 * i + 1] << 32;
        }
        if (n & 1) {
            dst[n / 2] = src[n - 1];
        }
    } else if constexpr (sizeof(L) == 2) {
        for (i = 0; i < n; i++) {
            dst[2 * i] = (u16)src[i];
            dst[2 * i + 1] = (u16)(src[i] >> 16);
        }
    } else {
        for (i = 0; i < n; i++) {
            dst[i] = src[i];
        }
    }
    while (count > 0 && dst[count - 1] == 0) {
        count--;
    }
    return count;
}

/**
 * Convert L limbs into 32-bit limbs.
 *
 * @param dst Receives n 32-bit limbs.
 * @param src The L limbs.
 * @param count The number of L limbs in src. Limbs above count are 0.
 * @param n The number of 32-bit limbs to write.
 */
template <class L> inline void unpack(u32 *dst, const L *src, int count, int n) {
    int i;
    for (i = 0; i < n; i++) {
        if constexpr (sizeof(L) == 8) {
            dst[i] = i / 2 < count ? (u32)(src[i / 2] >> (32 * (i & 1))) : 0;
        } else if constexpr (sizeof(L) == 2) {
            u32 lo = 2 * i < count ? src[2 * i] : 0;
            u32 hi = 2 * i + 1 < count ? src[2 * i + 1] : 0;
            dst[i] = lo | hi << 16;
        } else {
            dst[i] = i < count ? src[i] : 0;
        }
    }
}

/**
 * Multiply two numbers of 32-bit limbs with L limbs inside: r = a * b.
 *
 * @param r Receives an + bn + 1 32-bit limbs. It must not overlap a or b.
 * @param a The first factor, an limbs. an must be at most kMaxU32Limbs.
 * @param an The number of limbs in a.
 * @param b The second factor, bn limbs. bn must be at most kMaxU32Limbs.
 * @param bn The number of limbs in b.
 */
template <class L> inline void mul_limbs(u32 *r, const u32 *a, int an, const u32 *b, int bn) {
    if constexpr (sizeof(L) == 4) {
        mul_core<u32>(r, a, an, b, bn);
        r[an + bn] = 0;
    } else {
        L aw[kMaxLimbs<L>];
        L bw[kMaxLimbs<L>];
        L rw[2 * kMaxLimbs<L>];
        int anw = pack<L>(aw, a, an);
        int bnw = pack<L>(bw, b, bn);
        if (anw == 0 || bnw == 0) {
            unpack<L>(r, rw, 0, an + bn + 1);
            return;
        }
        mul_core<L>(rw, aw, anw, bw, bnw);
        unpack<L>(r, rw, anw + bnw, an + bn + 1);
    }
}

/**
 * Find the remainder of 32-bit limb numbers with L limbs inside: r = a mod m.
 *
 * @param r Receives n 32-bit limbs of the remainder. r can be a.
 * @param a The dividend, len limbs. len must be at most kMaxU32Limbs - 2.
 * @param len The number of limbs in a.
 * @param m The divisor, n limbs. The top limb must not be 0.
 * @param n The number of limbs in m. It must be 1 or more.
 */
template <class L> inline void mod_limbs(u32 *r, const u32 *a, int len, const u32 *m, int n) {
    // mod_core normalizes the packed numbers in place.
    L un[kMaxLimbs<L> + 1];
    L vn[kMaxLimbs<L>];
    int lenw = pack<L>(un, a, len);
    int nw = pack<L>(vn, m, n);
    if (lenw < nw) {
        unpack<L>(r, un, lenw, n);
        return;
    }
    mod_core<L>(un, vn, un, lenw, vn, nw);
    unpack<L>(r, un, nw, n);
}

/**
 * Montgomery multiplication of 32-bit limb numbers with L limbs inside.
 * L must be u16 or u32. R is 2^(32 * nw) for all limb widths.
 *
 * @param r Receives nw limbs of the result. r can be a or b.
 * @param a The first factor, nw limbs, less than n.
 * @param b The second factor, nw limbs, less than n.
 * @param n The odd modulus, nw limbs.
 * @param n0 The value -n^-1 mod 2^32.
 * @param nw The number of 32-bit limbs. It must be 32 or less.
 */
template <class L> inline void mont_mul(u32 *r, const u32 *a, const u32 *b, const u32 *n, u32 n0, int nw) {
    static_assert(sizeof(L) <= 4, "mont_mul needs 16-bit or 32-bit limbs");
    if constexpr (sizeof(L) == 4) {
        mont_core<u32>(r, a, b, n, n0, nw);
    } else {
        // Do not trim zero limbs: R depends on the limb count.
        L aw[64];
        L bw[64];
        L nwl[64];
        L rw[64];
        int nl = 2 * nw;
        for (int i = 0; i < nw; i++) {
            aw[2 * i] = (u16)a[i];
            aw[2 * i + 1] = (u16)(a[i] >> 16);
            bw[2 * i] = (u16)b[i];
            bw[2 * i + 1] = (u16)(b[i] >> 16);
            nwl[2 * i] = (u16)n[i];
            nwl[2 * i + 1] = (u16)(n[i] >> 16);
        }
        mont_core<L>(rw, aw, bw, nwl, (L)n0, nl);
        unpack<L>(r, rw, nl, nw);
    }
}

} // namespace bnlimbs
} // namespace

#endif // UMSKT_BN_LIMBS_H
