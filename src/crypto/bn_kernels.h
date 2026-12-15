/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#ifndef UMSKT_BN_KERNELS_H
#define UMSKT_BN_KERNELS_H

#include <stdint.h>

#include "wide_mul.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Montgomery multiplication with portable C code. See bn_kernels.inc.cpp. */
void umskt_mont_mul_scalar(uint32_t *r, const uint32_t *a, const uint32_t *b, const uint32_t *n, uint32_t n0, int nw);
/** Limb multiplication with portable C code. See bn_kernels.inc.cpp. */
void umskt_bn_mul_limbs_scalar(uint32_t *r, const uint32_t *a, int an, const uint32_t *b, int bn);

#if UMSKT_NATIVE_MUL128
/** Limb multiplication with 64-bit limbs inside. See bn_kernels_mul64.cpp. */
void umskt_bn_mul_limbs_mul64(uint32_t *r, const uint32_t *a, int an, const uint32_t *b, int bn);
/** Remainder of a long division with 64-bit limbs inside. See bn_kernels_mul64.cpp. */
void umskt_bn_mod_limbs_mul64(uint32_t *r, const uint32_t *a, int len, const uint32_t *m, int n);
#endif

#if defined(UMSKT_HAVE_SSE2_KERNELS)
/** Montgomery multiplication, compiled for SSE2. See bn_kernels.inc.cpp. */
void umskt_mont_mul_sse2(uint32_t *r, const uint32_t *a, const uint32_t *b, const uint32_t *n, uint32_t n0, int nw);
/** Limb multiplication, compiled for SSE2. See bn_kernels.inc.cpp. */
void umskt_bn_mul_limbs_sse2(uint32_t *r, const uint32_t *a, int an, const uint32_t *b, int bn);
#endif

#if defined(UMSKT_HAVE_AVX2_KERNELS)
/** Montgomery multiplication, compiled for AVX2. See bn_kernels.inc.cpp. */
void umskt_mont_mul_avx2(uint32_t *r, const uint32_t *a, const uint32_t *b, const uint32_t *n, uint32_t n0, int nw);
/** Limb multiplication, compiled for AVX2. See bn_kernels.inc.cpp. */
void umskt_bn_mul_limbs_avx2(uint32_t *r, const uint32_t *a, int an, const uint32_t *b, int bn);
#endif

/**
 * Select the fastest kernels that the processor can use.
 *
 * The BN functions call this function. It is safe to call it more than one time.
 */
void umskt_bn_dispatch_init(void);

#ifdef __cplusplus
}
#endif

#endif
