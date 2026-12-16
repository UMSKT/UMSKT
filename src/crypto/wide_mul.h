/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * The 64 x 64 = 128 bit multiplication and the 128 / 64 bit division, with
 * the fastest form that each compiler and processor gives. The confirmation
 * ID arithmetic and the 64-bit BN kernels use these functions.
 *
 * UMSKT_NATIVE_MUL128 is 1 if the processor has a 64-bit multiplication
 * with a 128-bit result (x86-64, ARM64, PowerPC64, RISC-V 64 and others),
 * else 0. When it is 0, mul128 uses four 32-bit multiplications (mul32x32).
 *
 * Define UMSKT_NO_NATIVE_MUL128 to use the 32-bit code on a 64-bit
 * processor: for example, to benchmark or test the code of the 32-bit
 * targets on a 64-bit computer.
 */

#ifndef UMSKT_WIDE_MUL_H
#define UMSKT_WIDE_MUL_H

#include "../stdint_short.h"

#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
#endif

#if defined(UMSKT_NO_NATIVE_MUL128)
#define UMSKT_NATIVE_MUL128 0
#elif defined(__SIZEOF_INT128__)
#define UMSKT_NATIVE_MUL128 1
#elif defined(_MSC_VER) && (defined(_M_X64) || defined(_M_AMD64) || defined(_M_ARM64))
#define UMSKT_NATIVE_MUL128 1
#else
#define UMSKT_NATIVE_MUL128 0
#endif

// UMSKT_LIMB16 is 1 on 16-bit processors (8086), else 0. These processors
// have a 16 x 16 = 32 bit multiplication only, and the compiler calls a
// library function for each 64-bit multiplication.
#if defined(__I86__) || defined(_M_I86)
#define UMSKT_LIMB16 1
#else
#define UMSKT_LIMB16 0
#endif

namespace umskt {

/**
 * Multiply two 32-bit numbers with four 16 x 16 = 32 bit multiplications.
 * mul32x32 uses this function on 16-bit processors. All builds compile it,
 * so that the unit tests can check it.
 *
 * @param a The first factor.
 * @param b The second factor.
 * @return The 64-bit product.
 */
inline u64 mul32x32_parts(u32 a, u32 b) {
    u16 al = (u16)a, ah = (u16)(a >> 16);
    u16 bl = (u16)b, bh = (u16)(b >> 16);
    u32 ll = (u32)al * bl;
    u32 lh = (u32)al * bh;
    u32 hl = (u32)ah * bl;
    u32 hh = (u32)ah * bh;
    u32 mid = (ll >> 16) + (u16)lh + (u16)hl;
    u32 hi = hh + (lh >> 16) + (hl >> 16) + (mid >> 16);
    return (u64)hi << 32 | (u32)(mid << 16 | (u16)ll);
}

/**
 * Multiply two 32-bit numbers and get the 64-bit product.
 *
 * On 16-bit processors (UMSKT_LIMB16) the function uses mul32x32_parts,
 * not the 64 x 64 bit library function of the compiler (__muldi3). Other
 * processors use one multiplication.
 *
 * @param a The first factor.
 * @param b The second factor.
 * @return The product.
 */
inline u64 mul32x32(u32 a, u32 b) {
#if UMSKT_LIMB16
    return mul32x32_parts(a, b);
#else
    return (u64)a * b;
#endif
}

/**
 * Multiply two 64-bit numbers and get the 128-bit product.
 *
 * The function uses u128 where the compiler has it, the MSVC
 * intrinsics on x64 and ARM64, and 32-bit parts on other processors.
 *
 * @param a The first factor.
 * @param b The second factor.
 * @param hi Receives the upper 64 bits of the product.
 * @return The lower 64 bits of the product.
 */
inline u64 mul128(u64 a, u64 b, u64 *hi) {
#if UMSKT_NATIVE_MUL128 && defined(__SIZEOF_INT128__)
    u128 r = (u128)a * b;
    *hi = (u64)(r >> 64);
    return (u64)r;
#elif UMSKT_NATIVE_MUL128 && defined(_MSC_VER) && (defined(_M_AMD64) || defined(_M_X64))
    return _umul128(a, b, hi);
#elif UMSKT_NATIVE_MUL128 && defined(_MSC_VER) && defined(_M_ARM64)
    *hi = __umulh(a, b);
    return a * b;
#else
    // a * b = ah * bh * 2^64 + (ah * bl + al * bh) * 2^32 + al * bl
    u32 ah = (u32)(a >> 32), al = (u32)a;
    u32 bh = (u32)(b >> 32), bl = (u32)b;
    u64 ad = mul32x32(ah, bl);
    u64 bd = mul32x32(al, bl);
    u64 adbc = ad + mul32x32(al, bh);
    u64 adbc_carry = adbc < ad ? 1 : 0;
    u64 lo = bd + (adbc << 32);
    u64 lo_carry = lo < bd ? 1 : 0;
    *hi = mul32x32(ah, bh) + (adbc >> 32) + (adbc_carry << 32) + lo_carry;
    return lo;
#endif
}

/**
 * Count the leading zero bits of a nonzero 64-bit number.
 *
 * @param x The number. It must not be 0.
 * @return The number of zero bits above the highest set bit (0 to 63).
 */
inline int clz64(u64 x) {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_clzll(x);
#else
    int n = 0;
    while (!(x & 0x8000000000000000ull)) {
        x <<= 1;
        n++;
    }
    return n;
#endif
}

/**
 * Divide a 128-bit number by a 64-bit number. The quotient must fit in
 * 64 bits: hi must be less than d.
 *
 * x86-64 uses the DIV instruction. Other processors use two steps of
 * 64 / 64 bit division with 32-bit quotient digits (Hacker's Delight,
 * divlu). The function does not use the 128-bit division of the compiler,
 * because the MSVC and clang-cl run time libraries do not have it.
 *
 * @param hi The upper 64 bits of the dividend. It must be less than d.
 * @param lo The lower 64 bits of the dividend.
 * @param d The divisor. It must not be 0.
 * @param rem Receives the remainder.
 * @return The quotient.
 */
inline u64 div128(u64 hi, u64 lo, u64 d, u64 *rem) {
#if (defined(__GNUC__) || defined(__clang__)) && defined(__x86_64__)
    u64 q, r;
    __asm__("divq %4" : "=a"(q), "=d"(r) : "a"(lo), "d"(hi), "rm"(d));
    *rem = r;
    return q;
#elif defined(_MSC_VER) && !defined(__clang__) && (defined(_M_X64) || defined(_M_AMD64))
    return _udiv128(hi, lo, d, rem);
#else
    const u64 b = 0x100000000ull;
    // Normalize: the top bit of the divisor must be set.
    int s = clz64(d);
    d <<= s;
    u64 un32 = s ? (hi << s) | (lo >> (64 - s)) : hi;
    u64 un10 = lo << s;
    u64 vn1 = d >> 32, vn0 = d & 0xFFFFFFFFu;
    u64 un1 = un10 >> 32, un0 = un10 & 0xFFFFFFFFu;

    // First quotient digit.
    u64 q1 = un32 / vn1;
    u64 rhat = un32 - q1 * vn1;
    while (q1 >= b || q1 * vn0 > b * rhat + un1) {
        q1--;
        rhat += vn1;
        if (rhat >= b) {
            break;
        }
    }
    u64 un21 = un32 * b + un1 - q1 * d;

    // Second quotient digit.
    u64 q0 = un21 / vn1;
    rhat = un21 - q0 * vn1;
    while (q0 >= b || q0 * vn0 > b * rhat + un0) {
        q0--;
        rhat += vn1;
        if (rhat >= b) {
            break;
        }
    }
    *rem = (un21 * b + un0 - q0 * d) >> s;
    return q1 * b + q0;
#endif
}

} // namespace umskt

#endif // UMSKT_WIDE_MUL_H
