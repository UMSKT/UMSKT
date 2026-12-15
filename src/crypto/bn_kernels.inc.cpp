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
void BN_KERNEL_FN(umskt_mont_mul)(uint32_t *r, const uint32_t *a, const uint32_t *b, const uint32_t *n, uint32_t n0, int nw) {
    uint32_t tmp[34];
    int i;
    int j;
    int ge;
    for (i = 0; i < nw + 2; i++) {
        tmp[i] = 0;
    }
    for (i = 0; i < nw; i++) {
        uint64_t carry = 0;
        uint32_t m;
        for (j = 0; j < nw; j++) {
            carry += (uint64_t)tmp[j] + (uint64_t)a[j] * b[i];
            tmp[j] = (uint32_t)carry;
            carry >>= 32;
        }
        carry += tmp[nw];
        tmp[nw] = (uint32_t)carry;
        tmp[nw + 1] = (uint32_t)(carry >> 32);
        m = tmp[0] * n0;
        carry = 0;
        for (j = 0; j < nw; j++) {
            carry += (uint64_t)tmp[j] + (uint64_t)m * n[j];
            tmp[j] = (uint32_t)carry;
            carry >>= 32;
        }
        carry += tmp[nw];
        tmp[nw] = (uint32_t)carry;
        tmp[nw + 1] += (uint32_t)(carry >> 32);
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
        uint32_t borrow = 0;
        for (i = 0; i < nw; i++) {
            uint64_t sub = (uint64_t)n[i] + borrow;
            r[i] = (uint32_t)((uint64_t)tmp[i] - sub);
            borrow = (uint64_t)tmp[i] < sub;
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
void BN_KERNEL_FN(umskt_bn_mul_limbs)(uint32_t *r, const uint32_t *a, int an, const uint32_t *b, int bn) {
    int i;
    int j;
    int top = an + bn;
    for (i = 0; i < top + 1; i++) {
        r[i] = 0;
    }
    for (i = 0; i < an; i++) {
        uint32_t carry = 0;
        for (j = 0; j < bn; j++) {
            // Shifts, not a union, so that the code is correct on big-endian processors.
            uint64_t acc = (uint64_t)a[i] * b[j] + r[i + j] + carry;
            r[i + j] = (uint32_t)acc;
            carry = (uint32_t)(acc >> 32);
        }
        r[i + bn] = carry;
    }
}

#undef BN_KERNEL_FN
#undef BN_KERNEL_PASTE
#undef BN_KERNEL_PASTE2
