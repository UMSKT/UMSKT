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
 * @FileCreated by Neo on 6/6/2023
 * @Maintainer Neo
 */

#ifndef UMSKT_BINK1998_H
#define UMSKT_BINK1998_H

#include "PIDGEN3.h"

EXPORT class PIDGEN3::BINK1998 {
public:
    static void Unpack(
            QWORD (&pRaw)[2],
             BOOL &pUpgrade,
            DWORD &pSerial,
            DWORD &pHash,
            QWORD &pSignature
    );

    static void Pack(
            QWORD (&pRaw)[2],
             BOOL pUpgrade,
            DWORD pSerial,
            DWORD pHash,
            QWORD pSignature
    );

    /**
     * Validate a BINK1998 product key.
     *
     * @param curve Curve of the BINK.
     * @param pKey Product key, 25 characters with no dashes.
     * @return true if the key is valid for the curve.
     */
    static bool Verify(
            const PIDGEN3::Curve &curve,
            const char (&pKey)[PK_LENGTH + NULL_TERMINATOR]
    );

    /**
     * Generate a BINK1998 product key.
     *
     * @param curve Curve of the BINK, with the order and the private key k as in keys.json.
     * @param pSerial Serial: channel ID * 1000000 + sequence.
     * @param pUpgrade Upgrade bit.
     * @param pKey Receives the key: 25 characters and a terminator.
     * @return false if the curve cannot generate keys or an operation fails.
     */
    static bool Generate(
            const PIDGEN3::Curve &curve,
               DWORD pSerial,
                BOOL pUpgrade,
                char (&pKey)[PK_LENGTH + NULL_TERMINATOR]
    );
};

#endif //UMSKT_BINK1998_H
