/**
 * This file is a part of the UMSKT Project
 *
 * Copyleft (C) 2019-2023 UMSKT Contributors (et.al.)
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.

 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * @FileCreated by Neo on 6/25/2023
 * @Maintainer Neo
 */

#include "libumskt.h"
#include "confid/confid.h"
#include "pidgen3/PIDGEN3.h"
#include "pidgen3/BINK1998.h"
#include "pidgen3/BINK2002.h"
#include "pidgen2/PIDGEN2.h"

#include <new>
#include <stdlib.h>

/**
 * Generate a confirmation ID from an installation ID.
 *
 * @param installation_id_str Installation ID.
 * @param confirmation_id Receives the confirmation ID and a terminator.
 * @param mode Product mode (ConfirmationID modes).
 * @param productid Product ID, for the modes that need it.
 * @param bypassVersion true to skip the version check of the installation ID.
 * @return 0 on success, else an error code.
 */
FNEXPORT int ConfirmationID_Generate(const char* installation_id_str, char confirmation_id[49], int mode, const char *productid, bool bypassVersion) {
    return ConfirmationID::Generate(installation_id_str, confirmation_id, mode, productid, bypassVersion);
}

/**
 * Copy a product key into the fixed-size buffer of the PIDGEN3 functions.
 *
 * @param dst Destination buffer.
 * @param src Product key with 25 characters and no dashes.
 */
static void copyKey(char (&dst)[PK_LENGTH + NULL_TERMINATOR], const char *src) {
    memset(dst, 0, sizeof(dst));
    if (src) {
        strncpy(dst, src, PK_LENGTH);
    }
}

FNEXPORT void PIDGEN3_Curve_free(PIDGEN3::Curve *curve);

/**
 * Load the curve of a BINK from decimal strings.
 *
 * @param p Prime of the field.
 * @param a Curve coefficient a.
 * @param b Curve coefficient b.
 * @param gx Coordinate x of the generator.
 * @param gy Coordinate y of the generator.
 * @param kx Coordinate x of the public key.
 * @param ky Coordinate y of the public key.
 * @param n Order of the generator, or NULL to validate keys only.
 * @param k Private key, or NULL to validate keys only.
 * @return The curve, or NULL on error. Free it with PIDGEN3_Curve_free().
 */
FNEXPORT PIDGEN3::Curve *PIDGEN3_Curve_new(const char *p, const char *a, const char *b, const char *gx, const char *gy,
                                           const char *kx, const char *ky, const char *n, const char *k) {
    // malloc and placement new: the global operator new of some C++
    // libraries pulls in their exception code, which UMSKT does not use.
    void *memory = malloc(sizeof(PIDGEN3::Curve));
    if (!memory) {
        return NULL;
    }
    PIDGEN3::Curve *curve = new (memory) PIDGEN3::Curve();
    if (!curve->load(p, a, b, gx, gy, kx, ky, n, k)) {
        PIDGEN3_Curve_free(curve);
        return NULL;
    }
    return curve;
}

/**
 * Free a curve from PIDGEN3_Curve_new().
 *
 * @param curve The curve, or NULL.
 */
FNEXPORT void PIDGEN3_Curve_free(PIDGEN3::Curve *curve) {
    if (curve) {
        curve->~Curve();
        free(curve);
    }
}

/**
 * Validate a BINK1998 product key.
 *
 * @param curve The curve of the BINK.
 * @param key Product key, 25 characters with no dashes.
 * @return true if the key is valid.
 */
FNEXPORT bool PIDGEN3_BINK1998_Verify(const PIDGEN3::Curve *curve, const char *key) {
    char pKey[PK_LENGTH + NULL_TERMINATOR];
    copyKey(pKey, key);
    return curve && PIDGEN3::BINK1998::Verify(*curve, pKey);
}

/**
 * Generate a BINK1998 product key.
 *
 * @param curve The curve of the BINK, with the order and the private key.
 * @param pSerial Serial: channel ID * 1000000 + sequence.
 * @param pUpgrade Upgrade bit.
 * @param pKey Receives the key: 25 characters and a terminator.
 * @return true on success.
 */
FNEXPORT bool PIDGEN3_BINK1998_Generate(const PIDGEN3::Curve *curve, DWORD pSerial, BOOL pUpgrade,
                                        char pKey[PK_LENGTH + NULL_TERMINATOR]) {
    return curve && pKey &&
           PIDGEN3::BINK1998::Generate(*curve, pSerial, pUpgrade, *(char (*)[PK_LENGTH + NULL_TERMINATOR])pKey);
}

/**
 * Validate a BINK2002 product key.
 *
 * @param curve The curve of the BINK.
 * @param pSerial Receives the serial of the key, if not NULL.
 * @param key Product key, 25 characters with no dashes.
 * @return true if the key is valid.
 */
FNEXPORT bool PIDGEN3_BINK2002_Verify(const PIDGEN3::Curve *curve, DWORD *pSerial, const char *key) {
    char pKey[PK_LENGTH + NULL_TERMINATOR];
    copyKey(pKey, key);
    return curve && PIDGEN3::BINK2002::Verify(*curve, pSerial, pKey);
}

/**
 * Generate a BINK2002 product key.
 *
 * @param curve The curve of the BINK, with the order and the private key.
 * @param pChannelID Channel ID.
 * @param pAuthInfo AuthInfo value (10 bits).
 * @param pUpgrade Upgrade bit.
 * @param serMin Lowest serial that is accepted.
 * @param serMax Highest serial that is accepted.
 * @param pKey Receives the key: 25 characters and a terminator.
 * @return true on success.
 */
FNEXPORT bool PIDGEN3_BINK2002_Generate(const PIDGEN3::Curve *curve, DWORD pChannelID, DWORD pAuthInfo, BOOL pUpgrade,
                                        DWORD serMin, DWORD serMax, char pKey[PK_LENGTH + NULL_TERMINATOR]) {
    return curve && pKey &&
           PIDGEN3::BINK2002::Generate(*curve, pChannelID, pAuthInfo, pUpgrade, serMin, serMax,
                                       *(char (*)[PK_LENGTH + NULL_TERMINATOR])pKey);
}

/**
 * Generate a PIDGEN2 retail key.
 *
 * @param channelID Channel ID.
 * @param keyout Receives the key.
 * @return 0 on success.
 */
FNEXPORT int PIDGEN2_GenerateRetail(char* channelID, char* &keyout) {
    return PIDGEN2::GenerateRetail(channelID, keyout);
}

/**
 * Generate a PIDGEN2 OEM key.
 *
 * @param year Year.
 * @param day Day of the year.
 * @param oem OEM number.
 * @param keyout Receives the key.
 * @return 0 on success.
 */
FNEXPORT int PIDGEN2_GenerateOEM(char* year, char* day, char* oem, char* keyout) {
    return PIDGEN2::GenerateOEM(year, day, oem, keyout);
}
