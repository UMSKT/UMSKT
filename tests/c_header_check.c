/*
 * This file is a part of the UMSKT Project
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Compile check: include/umskt/umskt.h must compile as strict C89 (with
 * <stdint.h>). CMake compiles this file with -std=c89 -pedantic -Werror where
 * the compiler supports these options. It is not linked.
 */

#include <umskt/umskt.h>

/**
 * Use each type and each function of the header once, so that the compiler
 * examines all declarations.
 *
 * @return The interface version of the library.
 */
int umskt_c_header_check(void) {
    char key[UMSKT_PK_BUFFER_SIZE];
    char p2key[UMSKT_PIDGEN2_BUFFER_SIZE];
    char cid[UMSKT_CONFID_BUFFER_SIZE];
    PIDGEN2_KeyInfo info;
    PIDGEN3_Curve *curve = PIDGEN3_Curve_new("1", "0", "0", "0", "0", "0", "0", NULL, NULL);
    uint32_t serial = 0;
    static const char *const x[6] = {"0", "0", "0", "0", "0", "1"};
    ConfirmationID_Params *params;
    (void)PIDGEN3_Curve_canGenerate(curve);
    (void)PIDGEN3_BINK1998_Verify(curve, "");
    (void)PIDGEN3_BINK1998_Generate(curve, 0, 0, key);
    (void)PIDGEN3_BINK2002_Verify(curve, &serial, "");
    (void)PIDGEN3_BINK2002_Generate(curve, 0, 0, 0, 0, 0, key);
    PIDGEN3_Curve_free(curve);
    (void)PIDGEN2_Verify("", &info);
    (void)PIDGEN2_Generate(&info, p2key);
    params = ConfirmationID_Params_new("102011604035381881", x, "1", "1");
    (void)ConfirmationID_ActivationName(UMSKT_CONFID_MODE_WINDOWS);
    (void)ConfirmationID_Generate(params, "", cid, UMSKT_CONFID_MODE_WINDOWS, NULL, 0);
    ConfirmationID_Params_free(params);
    (void)UMSKT_GetVersionString();
    return UMSKT_GetApiVersion();
}
