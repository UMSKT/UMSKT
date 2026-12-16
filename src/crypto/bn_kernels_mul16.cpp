/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * BN kernels with 16-bit limbs, for 16-bit processors (UMSKT_LIMB16). The
 * arithmetic is in bn_limbs.h.
 *
 * The 8086 has a 16 x 16 = 32 bit multiplication only. With 32-bit limbs
 * the compiler calls the 64-bit library function __muldi3 for each limb
 * pair. With 16-bit limbs each limb pair is one MUL instruction. All
 * builds compile these kernels, so that the unit tests can compare them
 * with the other kernels.
 */

#include "bn_kernels.h"
#include "bn_limbs.h"

#if UMSKT_I86_ROWS
// The two inner loops of the 16-bit kernels in 8086 assembly. clang makes
// the carries with branches and keeps the far pointers in memory, so
// each limb takes about 25 instructions. Here each limb takes 9, with the
// carry in BP. The calling convention is the one of the large and huge
// models: far call, arguments on the stack from [BP+6], far pointers as
// offset and segment, the result in AX. SI, DI, BP and DS must be kept.
// Arguments: [BP+6] r or u (far), [BP+10] b or v (far), [BP+14] n,
// [BP+16] a or q.
__asm__(
    ".section .text._umskt_mac_row16,\"ax\",@progbits\n"
    ".globl _umskt_mac_row16\n"
    "_umskt_mac_row16:\n"
    "    pushw %bp\n"
    "    movw %sp, %bp\n"
    "    pushw %si\n"
    "    pushw %di\n"
    "    pushw %ds\n"
    "    movw 14(%bp), %cx\n"
    "    movw 16(%bp), %bx\n"
    "    lesw 6(%bp), %di\n"
    "    ldsw 10(%bp), %si\n"
    "    xorw %bp, %bp\n"
    "    cld\n"
    "    jcxz 2f\n"
    "1:  lodsw\n"
    "    mulw %bx\n"
    "    addw %bp, %ax\n"
    "    adcw $0, %dx\n"
    "    addw %ax, %es:(%di)\n"
    "    adcw $0, %dx\n"
    "    movw %dx, %bp\n"
    "    incw %di\n"
    "    incw %di\n"
    "    loop 1b\n"
    "2:  movw %bp, %ax\n"
    "    popw %ds\n"
    "    popw %di\n"
    "    popw %si\n"
    "    popw %bp\n"
    "    lretw\n"
    ".section .text._umskt_msub_row16,\"ax\",@progbits\n"
    ".globl _umskt_msub_row16\n"
    "_umskt_msub_row16:\n"
    "    pushw %bp\n"
    "    movw %sp, %bp\n"
    "    pushw %si\n"
    "    pushw %di\n"
    "    pushw %ds\n"
    "    movw 14(%bp), %cx\n"
    "    movw 16(%bp), %bx\n"
    "    lesw 6(%bp), %di\n"
    "    ldsw 10(%bp), %si\n"
    "    xorw %bp, %bp\n"
    "    cld\n"
    "    jcxz 2f\n"
    "1:  lodsw\n"
    "    mulw %bx\n"
    "    addw %bp, %ax\n"
    "    adcw $0, %dx\n"
    "    subw %ax, %es:(%di)\n"
    "    adcw $0, %dx\n"
    "    movw %dx, %bp\n"
    "    incw %di\n"
    "    incw %di\n"
    "    loop 1b\n"
    "2:  movw %bp, %ax\n"
    "    popw %ds\n"
    "    popw %di\n"
    "    popw %si\n"
    "    popw %bp\n"
    "    lretw\n"
    ".text\n");
#endif

// bn_mod_limbs in mini_bn.cpp gives at most BN_MOD_STACK_LIMBS (72) 32-bit limbs.
static_assert(bnlimbs::kMaxU32Limbs >= 72 + 2, "bnlimbs::kMaxU32Limbs is too small");

/**
 * Multiply two unsigned numbers: r = a * b, with 16-bit limbs inside.
 *
 * Same contract as umskt_bn_mul_limbs_scalar. an and bn must be at most
 * bnlimbs::kMaxU32Limbs; larger values use the scalar kernel.
 *
 * @param r Receives the product, an + bn + 1 limbs.
 * @param a The first factor, an limbs.
 * @param an The number of limbs in a.
 * @param b The second factor, bn limbs.
 * @param bn The number of limbs in b.
 */
extern "C" void umskt_bn_mul_limbs_mul16(u32 *r, const u32 *a, int an, const u32 *b, int bn) {
    if (an > bnlimbs::kMaxU32Limbs || bn > bnlimbs::kMaxU32Limbs) {
        umskt_bn_mul_limbs_scalar(r, a, an, b, bn);
        return;
    }
    bnlimbs::mul_limbs<u16>(r, a, an, b, bn);
}

/**
 * Find the remainder r = a mod m, with 16-bit limbs inside.
 *
 * Same contract as umskt_bn_mod_limbs_mul64.
 *
 * @param r Receives n 32-bit limbs of the remainder. r can be a.
 * @param a The dividend, len 32-bit limbs.
 * @param len The number of limbs in a. It must be at most bnlimbs::kMaxU32Limbs - 2.
 * @param m The divisor, n 32-bit limbs. The top limb must not be 0.
 * @param n The number of limbs in m. It must be 1 or more and at most len.
 */
extern "C" void umskt_bn_mod_limbs_mul16(u32 *r, const u32 *a, int len, const u32 *m, int n) {
    bnlimbs::mod_limbs<u16>(r, a, len, m, n);
}

/**
 * Montgomery multiplication with 16-bit limbs inside.
 *
 * Same contract as umskt_mont_mul_scalar. R is 2^(32 * nw), as in the
 * other kernels.
 *
 * @param r Receives nw limbs of the result. r can be a or b.
 * @param a The first factor, nw limbs, less than n.
 * @param b The second factor, nw limbs, less than n.
 * @param n The odd modulus, nw limbs.
 * @param n0 The value -n^-1 mod 2^32.
 * @param nw The number of 32-bit limbs. It must be 32 or less.
 */
extern "C" void umskt_mont_mul_mul16(u32 *r, const u32 *a, const u32 *b, const u32 *n, u32 n0, int nw) {
    bnlimbs::mont_mul<u16>(r, a, b, n, n0, nw);
}
