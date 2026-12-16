/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#ifndef UMSKT_CPU_FEATURES_H
#define UMSKT_CPU_FEATURES_H

#ifdef __cplusplus
extern "C" {
#endif

/** Detect the processor features one time and keep the result. */
void umskt_cpu_init(void);
/** Find if the SSE2 code paths are usable. Returns 1 or 0. */
int umskt_cpu_has_sse2(void);
/** Find if the AVX2 code paths are usable. Returns 1 or 0. */
int umskt_cpu_has_avx2(void);

#ifdef __cplusplus
}
#endif

#endif
