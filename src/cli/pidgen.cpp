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
 * Load the curve of the BINK in the options, and show its parameters in
 * verbose mode.
 *
 * @param options Parsed options.
 * @param json Text of keys.json.
 * @param length Length of the text.
 * @param bink Receives the curve.
 * @return 0 on success, else the exit code of the program.
 */
static int load_bink(const Options *options, const char *json, int length, PIDGEN3::Curve &bink) {
    CurveStrings curve;
    if (!curve.load(json, length, options->binkid)) {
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
    if (!bink.load(curve.p, curve.a, curve.b, curve.gx, curve.gy, curve.kx, curve.ky, curve.order, curve.priv)) {
        outf("ERROR: The curve of BINK[%s] in %s is not valid\n", options->binkid, options->keysFilename);
        return 2;
    }
    return 0;
}

/**
 * Start the progress bar for a run of keys, if the options ask for it.
 *
 * @param options Parsed options.
 */
static void progress_begin(const Options *options) {
    if (!options->progress) {
        return;
    }
    g_progress_ctx.key_index = 0;
    g_progress_ctx.key_count = (unsigned)options->numKeys;
    g_progress_ctx.last_percent = -1;
    g_progress_ctx.last_phase = -1;
    g_progress_ctx.active = 1;
    g_progress_ctx.verbose_layout = options->verbose;
    g_progress_ctx.line_open = 0;
    UMSKT::setProgress(progress_callback, &g_progress_ctx);
}

/**
 * Stop the progress bar, if the options asked for it.
 *
 * @param options Parsed options.
 */
static void progress_end(const Options *options) {
    if (options->progress) {
        UMSKT::setProgress(NULL, NULL);
        g_progress_ctx.active = 0;
    }
}

/**
 * Generate and validate the number of keys in the options, and show them.
 * An invalid key is tried again, at most 64 times in total.
 *
 * @tparam S The key scheme: PIDGEN3::BINK1998 or PIDGEN3::BINK2002.
 * @tparam MakeKey A callable bool(char (&key)[PK_LENGTH + NULL_TERMINATOR])
 *         that generates one key.
 * @param options Parsed options.
 * @param bink The curve.
 * @param makeKey The generation step of the scheme.
 * @return Exit code of the program: 0 on success.
 */
template <class S, class MakeKey>
static int generate_keys(const Options *options, const PIDGEN3::Curve &bink, MakeKey &&makeKey) {
    char pKey[PK_LENGTH + NULL_TERMINATOR];
    int count = 0;
    int total = options->numKeys;
    int gaveUp = 0;
    memset(pKey, 0, sizeof(pKey));

    progress_begin(options);
    for (int i = 0; i < total; i++) {
        if (options->progress) {
            g_progress_ctx.key_index = (unsigned)count;
            g_progress_ctx.last_percent = -1;
            g_progress_ctx.last_phase = -1;
        }
        makeKey(pKey);
        if (options->progress) {
            UMSKT::setEcProgressPhase(UMSKT_PROGRESS_VERIFY);
            UMSKT::setMulProgress(1);
        }
        int valid = PIDGEN3::Scheme<S>::Verify(bink, pKey) ? 1 : 0;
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
    progress_end(options);

    if (gaveUp || count < options->numKeys) {
        if (options->progress) {
            progress_clear_line();
        }
        out_text("ERROR: failed to generate a valid product key\n");
        return 1;
    }
    if (options->verbose) {
        outf("\nSuccess count: %d/%d", count, total);
    }
    if (!options->nonewlines) {
        out_text("\n");
    }
    return 0;
}

/**
 * Validate the product key in the options and show the result.
 *
 * @tparam S The key scheme: PIDGEN3::BINK1998 or PIDGEN3::BINK2002.
 * @param options Parsed options.
 * @param json Text of keys.json.
 * @param length Length of the text.
 * @return Exit code of the program: 0 if the key is valid.
 */
template <class S>
static int validate_key(Options *options, const char *json, int length) {
    PIDGEN3::Curve bink;
    int status = load_bink(options, json, length, bink);
    if (status != 0) {
        return status;
    }
    char product_key[PK_LENGTH + NULL_TERMINATOR];
    memset(product_key, 0, sizeof(product_key));
    if (!strip_key(options->keyToCheck, product_key)) {
        out_text("ERROR: Product key is in an incorrect format!\n");
        return 1;
    }
    print_key(product_key, 0);
    out_text("\n");
    if (!PIDGEN3::Scheme<S>::Verify(bink, product_key)) {
        out_text("ERROR: Product key is invalid! Wrong BINK ID?\n");
        return 1;
    }
    out_text("Key validated successfully!\n");
    return 0;
}

/**
 * Generate BINK1998 (Windows XP type) product keys.
 *
 * @param options Parsed options.
 * @param json Text of keys.json.
 * @param length Length of the text.
 * @return Exit code of the program: 0 on success.
 */
int run_bink1998_generate(Options *options, const char *json, int length) {
    PIDGEN3::Curve bink;
    int status = load_bink(options, json, length, bink);
    if (status != 0) {
        return status;
    }
    DWORD nRaw = (DWORD)options->channelID * 1000000u;
    if ((options->serialMin == options->serialMax) && options->serialSet) {
        nRaw += (DWORD)(options->serialMin % 1000000);
    } else {
        int oRaw = (int)umskt::BigNum::random(19).low64();
        nRaw += (DWORD)(options->serialMin + (oRaw % (options->serialMax - options->serialMin + 1)));
    }
    if (options->verbose) {
        print_id(&nRaw);
    }
    return generate_keys<PIDGEN3::BINK1998>(options, bink, [&](char (&pKey)[PK_LENGTH + NULL_TERMINATOR]) {
        return PIDGEN3::BINK1998::Generate(bink, nRaw, options->upgrade, pKey);
    });
}

/**
 * Generate BINK2002 (Windows Server 2003 type) product keys, each with a
 * random AuthInfo value.
 *
 * @param options Parsed options.
 * @param json Text of keys.json.
 * @param length Length of the text.
 * @return Exit code of the program: 0 on success.
 */
int run_bink2002_generate(Options *options, const char *json, int length) {
    PIDGEN3::Curve bink;
    int status = load_bink(options, json, length, bink);
    if (status != 0) {
        return status;
    }
    if (options->verbose) {
        outf("> Channel ID: %03d\n", options->channelID);
    }
    return generate_keys<PIDGEN3::BINK2002>(options, bink, [&](char (&pKey)[PK_LENGTH + NULL_TERMINATOR]) {
        BYTE bytes[4] = {0, 0, 0, 0};
        umskt::Random::bytes(bytes, 4);
        DWORD pAuthInfo = umskt::loadLE32(bytes) & BITMASK(10);
        if (options->verbose) {
            outf("> AuthInfo: %u\n", pAuthInfo);
        }
        return PIDGEN3::BINK2002::Generate(bink, (DWORD)options->channelID, pAuthInfo, options->upgrade,
                                           (DWORD)options->serialMin, (DWORD)options->serialMax, pKey);
    });
}

/**
 * Validate a BINK1998 (Windows XP type) product key.
 *
 * @param options Parsed options.
 * @param json Text of keys.json.
 * @param length Length of the text.
 * @return Exit code of the program: 0 if the key is valid.
 */
int run_bink1998_validate(Options *options, const char *json, int length) {
    return validate_key<PIDGEN3::BINK1998>(options, json, length);
}

/**
 * Validate a BINK2002 (Windows Server 2003 type) product key.
 *
 * @param options Parsed options.
 * @param json Text of keys.json.
 * @param length Length of the text.
 * @return Exit code of the program: 0 if the key is valid.
 */
int run_bink2002_validate(Options *options, const char *json, int length) {
    return validate_key<PIDGEN3::BINK2002>(options, json, length);
}
