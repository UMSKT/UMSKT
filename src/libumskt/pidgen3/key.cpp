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
 * @FileCreated by Neo on 5/26/2023
 * @Maintainer Andrew
 */

#include "PIDGEN3.h"

/**
 * Convert a Base24 product key to a byte sequence of 16 bytes, least
 * significant byte first.
 *
 * @param byteSeq Receives the 16 bytes.
 * @param cdKey Product key. Dashes are ignored.
 */
void PIDGEN3::unbase24(BYTE *byteSeq, const char *cdKey) {
    BYTE pDecodedKey[PK_LENGTH + NULL_TERMINATOR]{};
    umskt::BigNum y;

    // Remove dashes from the CD-key and put it into a Base24 byte array.
    for (size_t i = 0, k = 0; cdKey[i] && k < PK_LENGTH; i++) {
        for (int j = 0; j < 24; j++) {
            if (cdKey[i] != '-' && cdKey[i] == pKeyCharset[j]) {
                pDecodedKey[k++] = (BYTE)j;
                break;
            }
        }
    }

    // Empty byte sequence.
    memset(byteSeq, 0, 16);

    // Calculate the weighed sum of byte array elements.
    for (int i = 0; i < PK_LENGTH; i++) {
        y.mulWord(PK_LENGTH - 1);
        y.addWord(pDecodedKey[i]);
    }

    // Place the number into the byte sequence, least significant byte first.
    y.toBytesLE(byteSeq, 16);
}

/**
 * Convert a byte sequence of 16 bytes, least significant byte first, to
 * a Base24 product key.
 *
 * @param cdKey Receives 25 key characters and a terminator.
 * @param byteSeq The 16 bytes.
 */
void PIDGEN3::base24(char *cdKey, BYTE *byteSeq) {
    umskt::BigNum z = umskt::BigNum::fromBytesLE(byteSeq, 16);

    // 25 key characters plus the terminator. Callers pass PK_LENGTH + NULL_TERMINATOR.
    cdKey[PK_LENGTH] = 0;

    for (int i = 24; i >= 0; i--)
        cdKey[i] = pKeyCharset[z.divWord(24)];
}

/**
 * Convert a Base24 product key to the raw key value (two 64-bit words).
 */
void PIDGEN3::unbase24(QWORD (&raw)[2], const char *cdKey) {
    BYTE byteSeq[16];
    unbase24(byteSeq, cdKey);
    raw[0] = umskt::loadLE64(byteSeq);
    raw[1] = umskt::loadLE64(byteSeq + 8);
}

/**
 * Convert a raw key value (two 64-bit words) to a Base24 product key.
 */
void PIDGEN3::base24(char *cdKey, const QWORD (&raw)[2]) {
    BYTE byteSeq[16];
    umskt::storeLE64(byteSeq, raw[0]);
    umskt::storeLE64(byteSeq + 8, raw[1]);
    base24(cdKey, byteSeq);
}
