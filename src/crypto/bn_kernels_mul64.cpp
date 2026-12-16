/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * BN kernels with 64-bit limbs, for processors with a 64 x 64 = 128 bit
 * multiplication (UMSKT_NATIVE_MUL128). The arithmetic is in bn_limbs.h.
 *
 * With 64-bit limbs a 384-bit product needs 36 multiplications, not 144,
 * and a long division needs half the steps.
 */

#include "bn_kernels.h"
#include "bn_limbs.h"

#if UMSKT_NATIVE_MUL128

// bn_mod_limbs in mini_bn.cpp gives at most BN_MOD_STACK_LIMBS (72) 32-bit limbs.
static_assert(bnlimbs::kMaxU32Limbs >= 72 + 2, "bnlimbs::kMaxU32Limbs is too small");

/**
 * Multiply two unsigned numbers: r = a * b, with 64-bit limbs inside.
 *
 * Same contract as umskt_bn_mul_limbs_scalar: r receives an + bn + 1
 * 32-bit limbs and must not overlap a or b. an and bn must be at most
 * bnlimbs::kMaxU32Limbs; larger values use the scalar kernel.
 *
 * @param r Receives the product.
 * @param a The first factor, an limbs.
 * @param an The number of limbs in a.
 * @param b The second factor, bn limbs.
 * @param bn The number of limbs in b.
 */
extern "C" void umskt_bn_mul_limbs_mul64(u32 *r, const u32 *a, int an, const u32 *b, int bn) {
    if (an > bnlimbs::kMaxU32Limbs || bn > bnlimbs::kMaxU32Limbs) {
        umskt_bn_mul_limbs_scalar(r, a, an, b, bn);
        return;
    }
    bnlimbs::mul_limbs<u64>(r, a, an, b, bn);
}

/**
 * Find the remainder r = a mod m, with 64-bit limbs inside (Knuth,
 * TAOCP vol. 2, 4.3.1, algorithm D).
 *
 * @param r Receives n 32-bit limbs of the remainder. r can be a.
 * @param a The dividend, len 32-bit limbs.
 * @param len The number of limbs in a. It must be at most bnlimbs::kMaxU32Limbs - 2.
 * @param m The divisor, n 32-bit limbs. The top limb must not be 0.
 * @param n The number of limbs in m. It must be 1 or more and at most len.
 */
extern "C" void umskt_bn_mod_limbs_mul64(u32 *r, const u32 *a, int len, const u32 *m, int n) {
    bnlimbs::mod_limbs<u64>(r, a, len, m, n);
}

#endif
