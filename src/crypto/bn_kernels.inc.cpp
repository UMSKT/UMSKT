/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 */

#ifndef BN_KERNEL_SUFFIX
#error "BN_KERNEL_SUFFIX must be defined before including bn_kernels.inc.cpp"
#endif

#include "bn_limbs.h"

#define BN_KERNEL_PASTE2(a, b) a##_##b
#define BN_KERNEL_PASTE(a, b) BN_KERNEL_PASTE2(a, b)
#define BN_KERNEL_FN(name) BN_KERNEL_PASTE(name, BN_KERNEL_SUFFIX)

/**
 * Multiply two numbers in Montgomery form: r = a * b * R^-1 mod n.
 *
 * R is 2^(32 * nw). The result is less than n.
 * The compiler builds this function one time for each BN_KERNEL_SUFFIX
 * (scalar, sse2 and avx2). Only the code generation is different. The
 * arithmetic is bnlimbs::mont_core in bn_limbs.h.
 *
 * @param r Receives nw limbs of the result. r can be a or b.
 * @param a The first factor, nw limbs, less than n.
 * @param b The second factor, nw limbs, less than n.
 * @param n The odd modulus, nw limbs.
 * @param n0 The value -n^-1 mod 2^32.
 * @param nw The number of 32-bit limbs. It must be 32 or less.
 */
void BN_KERNEL_FN(umskt_mont_mul)(u32 *r, const u32 *a, const u32 *b, const u32 *n, u32 n0, int nw) {
    bnlimbs::mont_mul<u32>(r, a, b, n, n0, nw);
}

/**
 * Multiply two unsigned numbers: r = a * b.
 *
 * The compiler builds this function one time for each BN_KERNEL_SUFFIX
 * (scalar, sse2 and avx2). The arithmetic is bnlimbs::mul_core in bn_limbs.h.
 *
 * @param r Receives the product. It must have space for an + bn + 1 limbs,
 *          and it must not overlap a or b.
 * @param a The first factor, an limbs, least significant limb first.
 * @param an The number of limbs in a.
 * @param b The second factor, bn limbs, least significant limb first.
 * @param bn The number of limbs in b.
 */
void BN_KERNEL_FN(umskt_bn_mul_limbs)(u32 *r, const u32 *a, int an, const u32 *b, int bn) {
    bnlimbs::mul_limbs<u32>(r, a, an, b, bn);
}

#undef BN_KERNEL_FN
#undef BN_KERNEL_PASTE
#undef BN_KERNEL_PASTE2
