/**
 * This file is a part of the UMSKT Project
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * @FileCreated 2026-12-15
 * @Maintainer Neo
 *
 * Synthetic workloads for the hot paths of libumskt. This program is not
 * part of CI: run it by hand before and after a change to the BN, EC,
 * SHA-1 or kernel code (see doc/BENCHMARKS.md).
 *
 * Usage: umskt_bench [seconds per workload, default 1]
 */

#include <chrono>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../tests/test_vectors.h"
#include "crypto/bn_kernels.h"
#include "crypto/crypto.h"
#include "crypto/mini_openssl.h"
#include "libumskt/confid/confid.h"
#include "libumskt/confid/confid_math.h"
#include "libumskt/pidgen3/BINK1998.h"
#include "libumskt/pidgen3/BINK2002.h"

namespace {

/** Time for each workload, in seconds. */
double g_seconds = 1.0;

/**
 * Run a workload again and again for g_seconds, and write the rate.
 *
 * @tparam Fn A callable with no parameters: one operation.
 * @param name Name of the workload.
 * @param fn The operation.
 */
template <class Fn>
void measure(const char *name, Fn &&fn) {
    typedef std::chrono::steady_clock Clock;
    fn(); // warm up
    unsigned long long count = 0;
    Clock::time_point start = Clock::now();
    double elapsed = 0;
    do {
        for (int i = 0; i < 8; i++) {
            fn();
        }
        count += 8;
        elapsed = std::chrono::duration<double>(Clock::now() - start).count();
    } while (elapsed < g_seconds);
    double per = elapsed / (double)count;
    if (per >= 1e-3) {
        printf("%-34s %12.3f ms/op %12.0f op/s\n", name, per * 1e3, 1.0 / per);
    } else {
        printf("%-34s %12.3f us/op %12.0f op/s\n", name, per * 1e6, 1.0 / per);
    }
}

/**
 * Load a test curve, and stop the program if it is not valid.
 *
 * @param c The test curve.
 * @param out Receives the curve.
 */
void loadCurve(const TestCurve &c, PIDGEN3::Curve &out) {
    if (!out.load(c.p, c.a, c.b, c.gx, c.gy, c.kx, c.ky, c.n, c.priv)) {
        fprintf(stderr, "curve load failed\n");
        exit(1);
    }
}

/**
 * Measure the modular multiplication of the field of a curve.
 *
 * @param name Name of the workload.
 * @param c The test curve.
 */
void benchModMul(const char *name, const TestCurve &c) {
    umskt::BigNum p = umskt::BigNum::fromDecimal(c.p);
    umskt::BigNum x = umskt::BigNum::fromDecimal(c.gx);
    umskt::BigNum y = umskt::BigNum::fromDecimal(c.gy);
    measure(name, [&]() { x.modMul(y, p); });
}

/**
 * Measure the limb multiplication kernels directly, for the limb count of
 * a field.
 *
 * @param nw Number of 32-bit limbs of each factor.
 */
void benchKernels(int nw) {
    uint32_t a[32], b[32], r[65];
    for (int i = 0; i < nw; i++) {
        a[i] = 0x9E3779B9u * (uint32_t)(i + 1);
        b[i] = 0x85EBCA6Bu * (uint32_t)(i + 7);
    }
    char name[64];
    snprintf(name, sizeof(name), "mul_limbs scalar %dx%d", nw, nw);
    measure(name, [&]() { umskt_bn_mul_limbs_scalar(r, a, nw, b, nw); });
#if defined(UMSKT_HAVE_SSE2_KERNELS)
    snprintf(name, sizeof(name), "mul_limbs sse2 %dx%d", nw, nw);
    measure(name, [&]() { umskt_bn_mul_limbs_sse2(r, a, nw, b, nw); });
#endif
#if defined(UMSKT_HAVE_AVX2_KERNELS)
    snprintf(name, sizeof(name), "mul_limbs avx2 %dx%d", nw, nw);
    measure(name, [&]() { umskt_bn_mul_limbs_avx2(r, a, nw, b, nw); });
#endif
#if UMSKT_NATIVE_MUL128
    snprintf(name, sizeof(name), "mul_limbs mul64 %dx%d", nw, nw);
    measure(name, [&]() { umskt_bn_mul_limbs_mul64(r, a, nw, b, nw); });
#endif
}

} // namespace

/**
 * Run all workloads.
 *
 * @param argc Number of arguments.
 * @param argv Arguments: argv[1] is the time for each workload in seconds.
 * @return 0.
 */
int main(int argc, char **argv) {
    if (argc > 1) {
        g_seconds = atof(argv[1]);
    }
    PIDGEN3::Curve c2e, c54;
    loadCurve(kBink2E, c2e);
    loadCurve(kBink54, c54);

    benchKernels(12);
    benchKernels(16);
    benchModMul("BN_mod_mul 384-bit (BINK 2E)", kBink2E);
    benchModMul("BN_mod_mul 512-bit (BINK 54)", kBink54);

    umskt::BigNum k = umskt::BigNum::fromDecimal(kBink2E.priv);
    umskt::EcPoint r2e(c2e.curve), r54(c54.curve);
    umskt::BigNum s384 = umskt::BigNum::random(384), s512 = umskt::BigNum::random(512);
    measure("EC point mul 384-bit scalar (2E)", [&]() { r2e.multiply(c2e.generator, s384); });
    measure("EC point mul 512-bit scalar (54)", [&]() { r54.multiply(c54.generator, s512); });

    uint8_t msg[200], digest[20];
    memset(msg, 0x5A, sizeof(msg));
    measure("SHA-1 200 bytes", [&]() { umskt::Sha1::digest(msg, sizeof(msg), digest); });

    char key[PK_LENGTH + NULL_TERMINATOR];
    measure("BINK1998 generate", [&]() { PIDGEN3::BINK1998::Generate(c2e, 640000000u, 0, key); });
    measure("BINK1998 validate", [&]() { PIDGEN3::BINK1998::Verify(c2e, key); });
    measure("BINK2002 generate", [&]() {
        PIDGEN3::BINK2002::Generate(c54, 640, 0x2AB, 0, 0, 999999, key);
    });
    measure("BINK2002 validate", [&]() { PIDGEN3::BINK2002::Verify(c54, NULL, key); });

    char cid[49];
    umskt::confid::ConfidParams windows{};
    if (!umskt::confid::ConfidParams::fromDecimal(kActWindows.p, kActWindows.x, kActWindows.priv,
                                                  kActWindows.iidKey, windows)) {
        fprintf(stderr, "The Windows XP activation constants are not valid.\n");
        return 1;
    }
    measure("Confirmation ID constants from keys.json", [&]() {
        umskt::confid::ConfidParams scratch{};
        umskt::confid::ConfidParams::fromDecimal(kActWindows.p, kActWindows.x, kActWindows.priv,
                                                 kActWindows.iidKey, scratch);
    });
    measure("Confirmation ID (Windows)", [&]() {
        ConfirmationID::Generate(windows, "253286028742154311079061239762245184619981623171292574", cid,
                                 ConfidMode::Windows, NULL, false);
    });
    (void)k;
    return 0;
}
