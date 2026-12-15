/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * PIDGEN2: the numeric CD keys of Windows 95, Windows NT 4.0, Office 97 and
 * other products of the same period. The keys have no signature. A digit
 * sum (the "mod 7" check) and a small set of rules make a key valid.
 *
 * Key formats (C = site, E = Office site check digit, N = serial digit,
 * K = mod 7 check digit, D = day, Y = year, T = any digit):
 *
 *   Retail (10 digits):   CCC-NNNNNNK
 *   Office 97 (11 digits): CCCE-NNNNNNK
 *   OEM (17 digits):      DDDYY-OEM-0NNNNNK-TTTTT
 */

#ifndef UMSKT_PIDGEN2_H
#define UMSKT_PIDGEN2_H

#include "../libumskt.h"

class PIDGEN2 {
public:
    /** Type of a PIDGEN2 key. The values agree with UMSKT_PIDGEN2_* in umskt.h. */
    enum KeyType {
        KEY_INVALID = 0,
        KEY_RETAIL = 1,
        KEY_OFFICE = 2,
        KEY_OEM = 3
    };

    /** Number of digits in each key type. */
    static const int RETAIL_DIGITS = 10;
    static const int OFFICE_DIGITS = 11;
    static const int OEM_DIGITS = 17;

    /** Size of a key buffer: the longest key with dashes ("DDDYY-OEM-0NNNNNK-TTTTT") and a terminator. */
    static const int KEY_BUFFER_SIZE = 24;

    /** Highest values of the fields. */
    static const DWORD MAX_SITE = 998;
    static const DWORD MAX_SERIAL = 999999;
    static const DWORD MAX_OEM_SERIAL = 99999;
    static const DWORD MAX_OEM_TAIL = 99999;
    static const DWORD MAX_DAY = 366;

    /**
     * The fields of a PIDGEN2 key, without the check digits.
     *
     * Retail and Office: site and serial.
     * OEM: day, year, serial (5 digits of the OEM block) and tail.
     */
    struct KeyInfo {
        KeyType type;
        DWORD site;    /**< Site (channel) ID, 0 to 998. Retail and Office. */
        DWORD serial;  /**< Serial without the check digit. 0 to 999999, or 0 to 99999 for OEM. */
        DWORD day;     /**< Day of the year, 1 to 366. OEM. */
        DWORD year;    /**< Last two digits of the year. OEM. */
        DWORD oemTail; /**< Last group of an OEM key, 0 to 99999. It has no check. OEM. */
    };

    /**
     * Get the mod 7 check digit for a number.
     *
     * @param body The digits before the check digit.
     * @return The digit 1 to 7 that makes the digit sum a multiple of 7.
     */
    static DWORD Mod7CheckDigit(DWORD body);

    /**
     * Tell if a number ends with a correct mod 7 check digit.
     *
     * @param value The digits, with the check digit last.
     * @return true if the digit sum is a multiple of 7 and the last digit is 1 to 7.
     */
    static bool isValidMod7(DWORD value);

    /**
     * Tell if a site ID is permitted. 333, 444, 555, 666, 777, 888 and 999 are not permitted.
     *
     * @param site Site ID.
     * @return true if the site ID is 0 to 998 and not in the list.
     */
    static bool isValidSite(DWORD site);

    /**
     * Get the check digit that follows the site ID in an Office 97 key.
     *
     * @param site Site ID.
     * @return The last digit of the site ID plus 1. After 9 it is 0.
     */
    static DWORD OfficeSiteCheckDigit(DWORD site);

    /**
     * Tell if an OEM year is permitted.
     *
     * @param year Last two digits of the year.
     * @return true for 95, 96, 97, 98, 99, 00, 01 and 02.
     */
    static bool isValidOEMYear(DWORD year);

    /**
     * Tell if an OEM day is permitted.
     *
     * @param day Day of the year.
     * @return true for 0 to 366. Generate uses 1 to 366 only.
     */
    static bool isValidOEMDay(DWORD day);

    /**
     * Get the permitted OEM year at an index, to select a year at random.
     *
     * @param index Any number. The function uses it modulo the number of years.
     * @return Last two digits of a permitted year.
     */
    static DWORD OEMYearAt(DWORD index);

    /**
     * Remove the dashes, the spaces and the "OEM" group from a key.
     *
     * @param key Key as the user typed it.
     * @param digits Receives the digits and a terminator: at least OEM_DIGITS + 1 bytes.
     * @return The type that agrees with the number of digits, or KEY_INVALID.
     */
    static KeyType Normalize(const char *key, char digits[OEM_DIGITS + 1]);

    /**
     * Validate a PIDGEN2 key. The type comes from the number of digits.
     *
     * @param key Key, with or without dashes.
     * @param info Receives the fields of the key, if not NULL. Set also if the key is not valid.
     * @return The type of the key if it is valid, else KEY_INVALID.
     */
    static KeyType Validate(const char *key, KeyInfo *info);

    /**
     * Generate a PIDGEN2 key from its fields. The function adds the check digits.
     *
     * @param info Fields of the key. info.type selects the format.
     * @param keyOut Receives the key with dashes: KEY_BUFFER_SIZE bytes.
     * @return true on success. false if a field is out of range or not permitted.
     */
    static bool Generate(const KeyInfo &info, char keyOut[KEY_BUFFER_SIZE]);
};

#endif // UMSKT_PIDGEN2_H
