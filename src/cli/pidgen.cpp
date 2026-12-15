/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Product key generation and validation.
 */

#include "cli.h"

/**
 * Show the product ID that agrees with a BINK1998 serial, with the check digit.
 *
 * @param pid Serial value: channel ID * 1000000 + sequence.
 */
static void print_id(DWORD *pid) {
    char raw[12];
    char b[6];
    char c[8];
    int i;
    int digit = 0;
    snprintf(raw, sizeof(raw), "%09u", pid[0]);
    strncpy(b, raw, 3);
    b[3] = 0;
    strcpy(c, raw + 3);
    for (i = 0; i < 6; i++) {
        digit -= c[i] - '0';
    }
    while (digit < 0) {
        digit += 7;
    }
    c[6] = (char)(digit + '0');
    c[7] = 0;
    outf("> Product ID: PPPPP-%s-%s-23xxx\n", b, c);
}

/**
 * Show a product key of 25 characters, in groups of five.
 *
 * @param pk Product key without dashes.
 * @param nodashes Non-zero to show the key without dashes.
 */
static void print_key(const char *pk, int nodashes) {
    char groups[5][6];
    int i;
    for (i = 0; i < 5; i++) {
        memcpy(groups[i], pk + i * 5, 5);
        groups[i][5] = 0;
    }
    if (nodashes) {
        outf("%s%s%s%s%s", groups[0], groups[1], groups[2], groups[3], groups[4]);
    } else {
        outf("%s-%s-%s-%s-%s", groups[0], groups[1], groups[2], groups[3], groups[4]);
    }
}

/**
 * Remove spaces and dashes from a product key, change it to upper case and check its characters.
 *
 * @param in_key Product key as the user typed it.
 * @param out_key Receives the 25 key characters. The buffer must hold PK_LENGTH characters.
 * @return 1 if the result has exactly 25 valid characters, else 0.
 */
static int strip_key(const char *in_key, char out_key[PK_LENGTH]) {
    const char *p = in_key;
    size_t i = 0;
    for (; *p; p++) {
        int j;
        if (*p == ' ' || *p == '-') {
            continue;
        }
        if (i >= PK_LENGTH) {
            return 0;
        }
        for (j = 0; PIDGEN3::pKeyCharset[j]; j++) {
            char ch = *p;
            if (ch >= 'a' && ch <= 'z') {
                ch = (char)(ch - 32);
            }
            if (ch == PIDGEN3::pKeyCharset[j]) {
                out_key[i++] = ch;
                break;
            }
        }
    }
    return i == PK_LENGTH;
}

/**
 * Generate or validate product keys with the BINK in the options.
 *
 * @param options Parsed options.
 * @param json Text of keys.json.
 * @param length Length of the text.
 * @return Exit code of the program: 0 on success.
 */
int run_keys(Options *options, const char *json, int length) {
    Curve curve;
    BIGNUM *privateKey = NULL;
    BIGNUM *genOrder = NULL;
    EC_POINT *genPoint = NULL;
    EC_POINT *pubPoint = NULL;
    EC_GROUP *eCurve = NULL;
    char pKey[PK_LENGTH + NULL_TERMINATOR];
    int count = 0;
    int total = options->numKeys;
    int gaveUp = 0;
    int i;
    int bink_id = 0;
    memset(pKey, 0, sizeof(pKey));
    if (!curve_load(json, length, options->binkid, &curve)) {
        outf("ERROR: Unable to parse keys from %s\n", options->keysFilename);
        return 2;
    }
    if (options->verbose) {
        out_text("----------------------------------------------------------- \n");
        outf("Loaded the following elliptic curve parameters: BINK[%s]\n", options->binkid);
        out_text("----------------------------------------------------------- \n");
        outf(" P: %s\n", curve.p);
        outf(" a: %s\n", curve.a);
        outf(" b: %s\n", curve.b);
        outf("Gx: %s\n", curve.gx);
        outf("Gy: %s\n", curve.gy);
        outf("Kx: %s\n", curve.kx);
        outf("Ky: %s\n", curve.ky);
        outf(" n: %s\n", curve.order);
        outf(" k: %s\n", curve.priv);
        out_text("\n");
    }
    privateKey = BN_new();
    genOrder = BN_new();
    BN_dec2bn(&genOrder, curve.order);
    BN_dec2bn(&privateKey, curve.priv);
    eCurve = PIDGEN3::initializeEllipticCurve(curve.p, curve.a, curve.b, curve.gx, curve.gy, curve.kx, curve.ky, genPoint, pubPoint);
    parse_hex(options->binkid, &bink_id);

    if (options->applicationMode == MODE_BINK1998_GENERATE) {
        DWORD nRaw = (DWORD)options->channelID * 1000000u;
        if ((options->serialMin == options->serialMax) && options->serialSet) {
            nRaw += (DWORD)(options->serialMin % 1000000);
        } else {
            BIGNUM *bnrand = BN_new();
            char *cRaw;
            int oRaw = 0;
            UMSKT::umskt_bn_rand(bnrand, 19, BN_RAND_TOP_ANY, BN_RAND_BOTTOM_ANY);
            cRaw = BN_bn2dec(bnrand);
            if (cRaw) {
                parse_int(cRaw, &oRaw);
                free(cRaw);
            }
            nRaw += (DWORD)(options->serialMin + (oRaw % (options->serialMax - options->serialMin + 1)));
            BN_free(bnrand);
        }
        if (options->verbose) {
            print_id(&nRaw);
        }
        BN_sub(privateKey, genOrder, privateKey);
        if (options->progress) {
            g_progress_ctx.key_index = 0;
            g_progress_ctx.key_count = (unsigned)options->numKeys;
            g_progress_ctx.last_percent = -1;
            g_progress_ctx.last_phase = -1;
            g_progress_ctx.active = 1;
            g_progress_ctx.verbose_layout = options->verbose;
            g_progress_ctx.line_open = 0;
            UMSKT::setProgress(progress_callback, &g_progress_ctx);
        }
        for (i = 0; i < total; i++) {
            int valid;
            if (options->progress) {
                g_progress_ctx.key_index = (unsigned)count;
                g_progress_ctx.last_percent = -1;
                g_progress_ctx.last_phase = -1;
            }
            PIDGEN3::BINK1998::Generate(eCurve, genPoint, genOrder, privateKey, nRaw, options->upgrade, pKey);
            if (options->progress) {
                UMSKT::setEcProgressPhase(UMSKT_PROGRESS_VERIFY);
                UMSKT::setMulProgress(1);
            }
            valid = PIDGEN3::BINK1998::Verify(eCurve, genPoint, pubPoint, pKey);
            if (options->progress) {
                UMSKT::setMulProgress(0);
                UMSKT::setProgressLabel(NULL);
                progress_clear_line();
            }
            if (valid) {
                print_key(pKey, options->nodashes);
                if (i < total - 1 || options->verbose) {
                    out_text("\n");
                }
                count += valid;
            } else {
                if (options->verbose) {
                    print_key(pKey, options->nodashes);
                    out_text(" [Invalid]");
                    if (i < total - 1) {
                        out_text("\n");
                    }
                }
                total++;
                if (total > options->numKeys + 64) {
                    gaveUp = 1;
                    break;
                }
            }
        }
        if (options->progress) {
            UMSKT::setProgress(NULL, NULL);
            g_progress_ctx.active = 0;
        }
    } else if (options->applicationMode == MODE_BINK2002_GENERATE) {
        if (options->verbose) {
            outf("> Channel ID: %03d\n", options->channelID);
        }
        if (options->progress) {
            g_progress_ctx.key_index = 0;
            g_progress_ctx.key_count = (unsigned)options->numKeys;
            g_progress_ctx.last_percent = -1;
            g_progress_ctx.last_phase = -1;
            g_progress_ctx.active = 1;
            g_progress_ctx.verbose_layout = options->verbose;
            g_progress_ctx.line_open = 0;
            UMSKT::setProgress(progress_callback, &g_progress_ctx);
        }
        for (i = 0; i < total; i++) {
            DWORD pAuthInfo = 0;
            int valid;
            UMSKT::umskt_rand_bytes((BYTE *)&pAuthInfo, 4);
            pAuthInfo &= BITMASK(10);
            if (options->verbose) {
                outf("> AuthInfo: %u\n", pAuthInfo);
            }
            if (options->progress) {
                g_progress_ctx.key_index = (unsigned)count;
                g_progress_ctx.last_percent = -1;
                g_progress_ctx.last_phase = -1;
            }
            PIDGEN3::BINK2002::Generate(eCurve, genPoint, genOrder, privateKey, (DWORD)options->channelID, pAuthInfo, options->upgrade, (DWORD)options->serialMin, (DWORD)options->serialMax, pKey);
            if (options->progress) {
                UMSKT::setEcProgressPhase(UMSKT_PROGRESS_VERIFY);
                UMSKT::setMulProgress(1);
            }
            valid = PIDGEN3::BINK2002::Verify(eCurve, genPoint, pubPoint, NULL, pKey);
            if (options->progress) {
                UMSKT::setMulProgress(0);
                UMSKT::setProgressLabel(NULL);
                progress_clear_line();
            }
            if (valid) {
                print_key(pKey, options->nodashes);
                if (i < total - 1 || options->verbose) {
                    out_text("\n");
                }
                count += valid;
            } else {
                if (options->verbose) {
                    print_key(pKey, options->nodashes);
                    out_text(" [Invalid]");
                    if (i < total - 1) {
                        out_text("\n");
                    }
                }
                total++;
                if (total > options->numKeys + 64) {
                    gaveUp = 1;
                    break;
                }
            }
        }
        if (options->progress) {
            UMSKT::setProgress(NULL, NULL);
            g_progress_ctx.active = 0;
        }
    } else if (options->applicationMode == MODE_BINK1998_VALIDATE || options->applicationMode == MODE_BINK2002_VALIDATE) {
        char product_key[PK_LENGTH + NULL_TERMINATOR];
        memset(product_key, 0, sizeof(product_key));
        if (!strip_key(options->keyToCheck, product_key)) {
            out_text("ERROR: Product key is in an incorrect format!\n");
            curve_free(&curve);
            BN_free(privateKey);
            BN_free(genOrder);
            EC_GROUP_free(eCurve);
            EC_POINT_free(genPoint);
            EC_POINT_free(pubPoint);
            return 1;
        }
        print_key(product_key, 0);
        out_text("\n");
        if (options->applicationMode == MODE_BINK1998_VALIDATE) {
            if (!PIDGEN3::BINK1998::Verify(eCurve, genPoint, pubPoint, product_key)) {
                out_text("ERROR: Product key is invalid! Wrong BINK ID?\n");
                curve_free(&curve);
                BN_free(privateKey);
                BN_free(genOrder);
                EC_GROUP_free(eCurve);
                EC_POINT_free(genPoint);
                EC_POINT_free(pubPoint);
                return 1;
            }
        } else if (!PIDGEN3::BINK2002::Verify(eCurve, genPoint, pubPoint, NULL, product_key)) {
            out_text("ERROR: Product key is invalid! Wrong BINK ID?\n");
            curve_free(&curve);
            BN_free(privateKey);
            BN_free(genOrder);
            EC_GROUP_free(eCurve);
            EC_POINT_free(genPoint);
            EC_POINT_free(pubPoint);
            return 1;
        }
        out_text("Key validated successfully!\n");
        curve_free(&curve);
        BN_free(privateKey);
        BN_free(genOrder);
        EC_GROUP_free(eCurve);
        EC_POINT_free(genPoint);
        EC_POINT_free(pubPoint);
        return 0;
    }

    if (gaveUp || count < options->numKeys) {
        if (options->progress) {
            progress_clear_line();
        }
        out_text("ERROR: failed to generate a valid product key\n");
        curve_free(&curve);
        BN_free(privateKey);
        BN_free(genOrder);
        EC_GROUP_free(eCurve);
        EC_POINT_free(genPoint);
        EC_POINT_free(pubPoint);
        return 1;
    }
    if (options->verbose) {
        outf("\nSuccess count: %d/%d", count, total);
    }
    if (!options->nonewlines) {
        out_text("\n");
    }
    curve_free(&curve);
    BN_free(privateKey);
    BN_free(genOrder);
    EC_GROUP_free(eCurve);
    EC_POINT_free(genPoint);
    EC_POINT_free(pubPoint);
    (void)bink_id;
    return 0;
}
