/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * PIDGEN2 key validation and generation. Refer to PIDGEN2.h for the formats.
 */

#include "PIDGEN2.h"

/** Permitted OEM years (last two digits). */
static const DWORD validOEMYears[] = {95, 96, 97, 98, 99, 0, 1, 2};

/** Number of permitted OEM years. */
static const DWORD validOEMYearCount = sizeof(validOEMYears) / sizeof(validOEMYears[0]);

/**
 * Read a run of decimal digits as a number.
 *
 * @param digits First digit.
 * @param count Number of digits to read.
 * @return The value of the digits.
 */
static DWORD readDigits(const char *digits, int count) {
    DWORD value = 0;
    for (int i = 0; i < count; i++) {
        value = value * 10 + (DWORD)(digits[i] - '0');
    }
    return value;
}

/**
 * Write a number as a fixed count of decimal digits, with leading zeros.
 *
 * @param out Receives the digits. No terminator is written.
 * @param value The number. It must have no more than count digits.
 * @param count Number of digits to write.
 * @return Pointer to the byte after the last digit.
 */
static char *writeDigits(char *out, DWORD value, int count) {
    for (int i = count - 1; i >= 0; i--) {
        out[i] = (char)('0' + value % 10);
        value /= 10;
    }
    return out + count;
}

/**
 * Get the mod 7 check digit for a number. Refer to PIDGEN2.h.
 */
DWORD PIDGEN2::Mod7CheckDigit(DWORD body) {
    DWORD sum = 0;
    while (body != 0) {
        sum += body % 10;
        body /= 10;
    }
    return 7 - (sum % 7);
}

/**
 * Tell if a number ends with a correct mod 7 check digit. Refer to PIDGEN2.h.
 */
bool PIDGEN2::isValidMod7(DWORD value) {
    return Mod7CheckDigit(value / 10) == value % 10;
}

/**
 * Tell if a site ID is permitted. Refer to PIDGEN2.h.
 */
bool PIDGEN2::isValidSite(DWORD site) {
    if (site > MAX_SITE) {
        return false;
    }
    // 333, 444, ... 888 are not permitted. 999 is above MAX_SITE.
    return !(site >= 333 && site % 111 == 0);
}

/**
 * Get the check digit that follows the site ID in an Office 97 key. Refer to PIDGEN2.h.
 */
DWORD PIDGEN2::OfficeSiteCheckDigit(DWORD site) {
    return (site % 10 + 1) % 10;
}

/**
 * Tell if an OEM year is permitted. Refer to PIDGEN2.h.
 */
bool PIDGEN2::isValidOEMYear(DWORD year) {
    for (DWORD i = 0; i < validOEMYearCount; i++) {
        if (validOEMYears[i] == year) {
            return true;
        }
    }
    return false;
}

/**
 * Tell if an OEM day is permitted. Refer to PIDGEN2.h.
 */
bool PIDGEN2::isValidOEMDay(DWORD day) {
    return day <= MAX_DAY;
}

/**
 * Get the permitted OEM year at an index. Refer to PIDGEN2.h.
 */
DWORD PIDGEN2::OEMYearAt(DWORD index) {
    return validOEMYears[index % validOEMYearCount];
}

/**
 * Remove the dashes, the spaces and the "OEM" group from a key. Refer to PIDGEN2.h.
 */
PIDGEN2::KeyType PIDGEN2::Normalize(const char *key, char digits[OEM_DIGITS + 1]) {
    int count = 0;
    bool hasOEM = false;
    digits[0] = 0;
    if (key == NULL) {
        return KEY_INVALID;
    }
    for (const char *p = key; *p; p++) {
        char ch = *p;
        if (ch == '-' || ch == ' ') {
            continue;
        }
        if (ch >= '0' && ch <= '9') {
            if (count >= OEM_DIGITS) {
                return KEY_INVALID;
            }
            digits[count++] = ch;
            continue;
        }
        // The literal "OEM" group is permitted once, after the day and the year.
        if (!hasOEM && count == 5 && (p[0] | 0x20) == 'o' && (p[1] | 0x20) == 'e' && (p[2] | 0x20) == 'm') {
            hasOEM = true;
            p += 2;
            continue;
        }
        return KEY_INVALID;
    }
    digits[count] = 0;
    switch (count) {
        case RETAIL_DIGITS:
            return hasOEM ? KEY_INVALID : KEY_RETAIL;
        case OFFICE_DIGITS:
            return hasOEM ? KEY_INVALID : KEY_OFFICE;
        case OEM_DIGITS:
            return KEY_OEM;
        default:
            return KEY_INVALID;
    }
}

/**
 * Validate a PIDGEN2 key and give its fields. Refer to PIDGEN2.h.
 */
PIDGEN2::KeyType PIDGEN2::Validate(const char *key, KeyInfo *info) {
    char digits[OEM_DIGITS + 1];
    KeyInfo local;
    KeyInfo *out = info ? info : &local;
    bool valid = false;

    memset(out, 0, sizeof(*out));
    out->type = Normalize(key, digits);

    switch (out->type) {
        case KEY_RETAIL: {
            // CCC-NNNNNNK
            DWORD serialBlock = readDigits(digits + 3, 7);
            out->site = readDigits(digits, 3);
            out->serial = serialBlock / 10;
            valid = isValidSite(out->site) && isValidMod7(serialBlock);
            break;
        }
        case KEY_OFFICE: {
            // CCCE-NNNNNNK
            DWORD serialBlock = readDigits(digits + 4, 7);
            DWORD check = (DWORD)(digits[3] - '0');
            out->site = readDigits(digits, 3);
            out->serial = serialBlock / 10;
            valid = isValidSite(out->site) && check == OfficeSiteCheckDigit(out->site) && isValidMod7(serialBlock);
            break;
        }
        case KEY_OEM: {
            // DDDYY-OEM-0NNNNNK-TTTTT
            DWORD oemBlock = readDigits(digits + 5, 7);
            out->day = readDigits(digits, 3);
            out->year = readDigits(digits + 3, 2);
            out->serial = (oemBlock / 10) % 100000;
            out->oemTail = readDigits(digits + 12, 5);
            valid = isValidOEMDay(out->day) && isValidOEMYear(out->year) && digits[5] == '0' &&
                    isValidMod7(oemBlock);
            break;
        }
        default:
            break;
    }

    return valid ? out->type : KEY_INVALID;
}

/**
 * Generate a PIDGEN2 key from its fields. Refer to PIDGEN2.h.
 */
bool PIDGEN2::Generate(const KeyInfo &info, char keyOut[KEY_BUFFER_SIZE]) {
    char *p = keyOut;
    keyOut[0] = 0;

    switch (info.type) {
        case KEY_RETAIL:
        case KEY_OFFICE:
            if (!isValidSite(info.site) || info.serial > MAX_SERIAL) {
                return false;
            }
            p = writeDigits(p, info.site, 3);
            if (info.type == KEY_OFFICE) {
                p = writeDigits(p, OfficeSiteCheckDigit(info.site), 1);
            }
            *p++ = '-';
            p = writeDigits(p, info.serial, 6);
            p = writeDigits(p, Mod7CheckDigit(info.serial), 1);
            break;

        case KEY_OEM:
            if (info.day < 1 || info.day > MAX_DAY || !isValidOEMYear(info.year) ||
                info.serial > MAX_OEM_SERIAL || info.oemTail > MAX_OEM_TAIL) {
                return false;
            }
            p = writeDigits(p, info.day, 3);
            p = writeDigits(p, info.year, 2);
            memcpy(p, "-OEM-0", 6);
            p += 6;
            p = writeDigits(p, info.serial, 5);
            p = writeDigits(p, Mod7CheckDigit(info.serial), 1);
            *p++ = '-';
            p = writeDigits(p, info.oemTail, 5);
            break;

        default:
            return false;
    }

    *p = 0;
    return true;
}
