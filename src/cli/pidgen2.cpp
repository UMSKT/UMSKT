/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * PIDGEN2 key generation and validation (Windows 95, Windows NT 4.0, Office 97).
 */

#include "cli.h"

/**
 * Get a random number in a range.
 *
 * @param low Lowest value.
 * @param high Highest value. It must not be less than low.
 * @return A random number from low to high.
 */
static DWORD random_in_range(DWORD low, DWORD high) {
    DWORD value = 0;
    umskt::Random::bytes((BYTE *)&value, sizeof(value));
    return low + value % (high - low + 1);
}

/**
 * Show a PIDGEN2 key, with or without dashes.
 *
 * @param key Key with dashes, as PIDGEN2::Generate writes it.
 * @param nodashes Non-zero to remove the dashes. The "OEM" group stays.
 */
static void print_pidgen2_key(const char *key, int nodashes) {
    char out[PIDGEN2::KEY_BUFFER_SIZE];
    int j = 0;
    for (int i = 0; key[i]; i++) {
        if (nodashes && key[i] == '-') {
            continue;
        }
        out[j++] = key[i];
    }
    out[j] = 0;
    out_text(out);
}

/**
 * Show the fields of a PIDGEN2 key.
 *
 * @param info Fields of the key.
 */
static void print_pidgen2_info(const PIDGEN2::KeyInfo &info) {
    if (info.type == PIDGEN2::KEY_OEM) {
        outf("> Day: %03u Year: %02u OEM serial: %05u Tail: %05u\n", info.day, info.year, info.serial,
             info.oemTail);
    } else {
        outf("> Site: %03u Serial: %06u\n", info.site, info.serial);
    }
}

/**
 * Validate the PIDGEN2 key in the options.
 *
 * @param options Parsed options.
 * @return Exit code of the program: 0 if the key is valid, else 1.
 */
static int validate_pidgen2(const Options *options) {
    static const char *const typeNames[] = {"", "Retail", "Office 97", "OEM"};
    PIDGEN2::KeyInfo info;
    char digits[PIDGEN2::OEM_DIGITS + 1];
    PIDGEN2::KeyType format = PIDGEN2::Normalize(options->keyToCheck, digits);
    PIDGEN2::KeyType type = PIDGEN2::Validate(options->keyToCheck, &info);

    if (format == PIDGEN2::KEY_INVALID) {
        out_text("ERROR: Product key is in an incorrect format!\n");
        return 1;
    }
    outf("%s\n", options->keyToCheck);
    if (options->verbose) {
        outf("> Format: PIDGEN2 %s\n", typeNames[format]);
        print_pidgen2_info(info);
    }
    if (type == PIDGEN2::KEY_INVALID) {
        out_text("ERROR: Product key is invalid!\n");
        return 1;
    }
    out_text("Key validated successfully!\n");
    return 0;
}

/**
 * Generate PIDGEN2 keys of the type in the options.
 *
 * @param options Parsed options.
 * @return Exit code of the program: 0 on success.
 */
static int generate_pidgen2(const Options *options) {
    PIDGEN2::KeyInfo info;
    char key[PIDGEN2::KEY_BUFFER_SIZE];
    DWORD serialMax = (DWORD)options->serialMax;
    bool oem = options->pidgen2Type == PIDGEN2::KEY_OEM;

    memset(&info, 0, sizeof(info));
    info.type = (PIDGEN2::KeyType)options->pidgen2Type;

    if (!oem && (options->channelID < 0 || !PIDGEN2::isValidSite((DWORD)options->channelID))) {
        out_text("ERROR: the site ID must be 000 to 998, and not 333, 444, 555, 666, 777 or 888\n");
        return 1;
    }
    if (options->serialMin < 0 || options->serialMax < 0 || options->serialMin > options->serialMax) {
        out_text("ERROR: serial minimum cannot be greater than serial maximum\n");
        return 1;
    }
    if (oem) {
        if (!options->serialSet) {
            serialMax = PIDGEN2::MAX_OEM_SERIAL;
        } else if (serialMax > PIDGEN2::MAX_OEM_SERIAL) {
            out_text("ERROR: refusing to create an OEM key with a Serial not between 00000 and 99999\n");
            return 1;
        }
    } else if (serialMax > PIDGEN2::MAX_SERIAL) {
        out_text("ERROR: refusing to create a key with a Serial not between 000000 and 999999\n");
        return 1;
    }

    for (int i = 0; i < options->numKeys; i++) {
        info.site = (DWORD)options->channelID;
        info.serial = random_in_range((DWORD)options->serialMin, serialMax);
        if (oem) {
            info.day = random_in_range(1, PIDGEN2::MAX_DAY);
            info.year = PIDGEN2::OEMYearAt(random_in_range(0, 255));
            info.oemTail = random_in_range(0, PIDGEN2::MAX_OEM_TAIL);
        }
        if (!PIDGEN2::Generate(info, key) || PIDGEN2::Validate(key, NULL) != info.type) {
            out_text("ERROR: failed to generate a valid product key\n");
            return 1;
        }
        if (options->verbose) {
            print_pidgen2_info(info);
        }
        print_pidgen2_key(key, options->nodashes);
        if (i < options->numKeys - 1 || !options->nonewlines) {
            out_text("\n");
        }
    }
    return 0;
}

/**
 * Generate PIDGEN2 keys.
 *
 * @param options Parsed options.
 * @param json Not used: PIDGEN2 does not use keys.json.
 * @param length Not used.
 * @return Exit code of the program: 0 on success.
 */
int run_pidgen2_generate(Options *options, const char *json, JsonLength length) {
    (void)json;
    (void)length;
    return generate_pidgen2(options);
}

/**
 * Validate a PIDGEN2 key.
 *
 * @param options Parsed options.
 * @param json Not used: PIDGEN2 does not use keys.json.
 * @param length Not used.
 * @return Exit code of the program: 0 if the key is valid.
 */
int run_pidgen2_validate(Options *options, const char *json, JsonLength length) {
    (void)json;
    (void)length;
    return validate_pidgen2(options);
}
