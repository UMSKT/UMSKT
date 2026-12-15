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

#include "Scheme.h"

/**
 * The Windows XP type key scheme. Validation: P = sG + eK, and the key is
 * valid if SHA1(serial || P.x || P.y) gives the hash e.
 */
class PIDGEN3::BINK1998 : public PIDGEN3::Scheme<PIDGEN3::BINK1998> {
public:
    /** The fields of a BINK1998 key. */
    struct Fields {
        BOOL upgrade;     /**< Upgrade bit. */
        DWORD serial;     /**< Serial (30 bits): channel ID * 1000000 + sequence. */
        DWORD hash;       /**< Hash e (28 bits). */
        QWORD signature;  /**< Signature s (55 bits). */
    };

    /** Size in bits of the curve field. */
    static constexpr int kFieldBits = FIELD_BITS;

    /** The validation point is sG + eK. */
    static constexpr bool kSquareSignature = false;

    /**
     * Split the raw bits of a key into fields.
     *
     * @param pRaw The raw key value.
     * @param f Receives the fields.
     */
    static void Unpack(const RawKey &pRaw, Fields &f);

    /**
     * Join the fields of a key into raw bits. This is the opposite of Unpack.
     *
     * @param pRaw Receives the raw key value.
     * @param f The fields.
     */
    static void Pack(RawKey &pRaw, const Fields &f);

    /**
     * Get the scalars of the validation: e = hash, s = signature.
     *
     * @param f The fields.
     * @param e Receives e.
     * @param s Receives s.
     * @return false on error.
     */
    static bool verifyScalars(const Fields &f, umskt::BigNum &e, umskt::BigNum &s);

    /**
     * Do the hash check of the validation point.
     *
     * @param f The fields.
     * @param x Coordinate x of P.
     * @param y Coordinate y of P.
     * @return true if SHA1(serial || P.x || P.y) gives the hash of the fields.
     */
    static bool checkPoint(Fields &f, const umskt::BigNum &x, const umskt::BigNum &y);

    /**
     * Write the fields to the debug output.
     *
     * @param f The fields.
     */
    static void describe(const Fields &f);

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
