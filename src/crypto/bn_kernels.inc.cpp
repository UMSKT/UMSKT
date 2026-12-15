/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 */

#ifndef BN_KERNEL_SUFFIX
#error "BN_KERNEL_SUFFIX must be defined before including bn_kernels.inc.cpp"
#endif

#define BN_KERNEL_PASTE2(a, b) a##_##b
#define BN_KERNEL_PASTE(a, b) BN_KERNEL_PASTE2(a, b)
#define BN_KERNEL_FN(name) BN_KERNEL_PASTE(name, BN_KERNEL_SUFFIX)

/**
 * Multiply two numbers in Montgomery form: r = a * b * R^-1 mod n.
 *
 * R is 2^(32 * nw). The result is less than n.
 * The compiler builds this function one time for each BN_KERNEL_SUFFIX
 * (scalar, sse2 and avx2). Only the code generation is different.
 *
 * @param r Receives nw limbs of the result. r can be a or b.
 * @param a The first factor, nw limbs, less than n.
 * @param b The second factor, nw limbs, less than n.
 * @param n The odd modulus, nw limbs.
 * @param n0 The value -n^-1 mod 2^32.
 * @param nw The number of 32-bit limbs. It must be 32 or less.
 */
void BN_KERNEL_FN(umskt_mont_mul)(u32 *r, const u32 *a, const u32 *b, const u32 *n, u32 n0, int nw) {
    u32 tmp[34];
    int i;
    int j;
    int ge;
    for (i = 0; i < nw + 2; i++) {
        tmp[i] = 0;
    }
    for (i = 0; i < nw; i++) {
        u64 carry = 0;
        u32 m;
        for (j = 0; j < nw; j++) {
            carry += (u64)tmp[j] + (u64)a[j] * b[i];
            tmp[j] = (u32)carry;
            carry >>= 32;
        }
        carry += tmp[nw];
        tmp[nw] = (u32)carry;
        tmp[nw + 1] = (u32)(carry >> 32);
        m = tmp[0] * n0;
        carry = 0;
        for (j = 0; j < nw; j++) {
            carry += (u64)tmp[j] + (u64)m * n[j];
            tmp[j] = (u32)carry;
            carry >>= 32;
        }
        carry += tmp[nw];
        tmp[nw] = (u32)carry;
        tmp[nw + 1] += (u32)(carry >> 32);
        for (j = 0; j <= nw; j++) {
            tmp[j] = tmp[j + 1];
        }
        tmp[nw + 1] = 0;
    }
    ge = tmp[nw] != 0;
    if (!ge) {
        for (i = nw - 1; i >= 0; i--) {
            if (tmp[i] != n[i]) {
                ge = tmp[i] > n[i];
                break;
            }
            if (i == 0) {
                ge = 1;
            }
        }
    }
    if (ge) {
        u32 borrow = 0;
        for (i = 0; i < nw; i++) {
            u64 sub = (u64)n[i] + borrow;
            r[i] = (u32)((u64)tmp[i] - sub);
            borrow = (u64)tmp[i] < sub;
        }
    } else {
        for (i = 0; i < nw; i++) {
            r[i] = tmp[i];
        }
    }
}

/**
 * Multiply two unsigned numbers: r = a * b.
 *
 * The compiler builds this function one time for each BN_KERNEL_SUFFIX
 * (scalar, sse2 and avx2).
 *
 * @param r Receives the product. It must have space for an + bn + 1 limbs,
 *          and it must not overlap a or b.
 * @param a The first factor, an limbs, least significant limb first.
 * @param an The number of limbs in a.
 * @param b The second factor, bn limbs, least significant limb first.
 * @param bn The number of limbs in b.
 */
void BN_KERNEL_FN(umskt_bn_mul_limbs)(u32 *r, const u32 *a, int an, const u32 *b, int bn) {
    int i;
    int j;
    int top = an + bn;
    for (i = 0; i < top + 1; i++) {
        r[i] = 0;
    }
    for (i = 0; i < an; i++) {
        u32 carry = 0;
        for (j = 0; j < bn; j++) {
            // Shifts, not a union, so that the code is correct on big-endian processors.
            u64 acc = (u64)a[i] * b[j] + r[i + j] + carry;
            r[i + j] = (u32)acc;
            carry = (u32)(acc >> 32);
        }
        r[i + bn] = carry;
    }
}

#undef BN_KERNEL_FN
#undef BN_KERNEL_PASTE
#undef BN_KERNEL_PASTE2
