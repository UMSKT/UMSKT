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

#ifndef UMSKT_BINK2002_H
#define UMSKT_BINK2002_H

#include "Scheme.h"

/**
 * The Windows Server 2003 type key scheme. Validation: P = s(sG + eK) with
 * e = SHA1(5D || data || hash || AuthInfo), and the key is valid if
 * SHA1(79 || data || P.x || P.y) gives the hash.
 */
class PIDGEN3::BINK2002 : public PIDGEN3::Scheme<PIDGEN3::BINK2002> {
public:
    /** The fields of a BINK2002 key. */
    struct Fields {
        BOOL upgrade;     /**< Upgrade bit. */
        DWORD channelID;  /**< Channel ID (10 bits). */
        DWORD hash;       /**< Hash (31 bits). */
        QWORD signature;  /**< Signature s (62 bits). */
        DWORD authInfo;   /**< AuthInfo (10 bits). */
        DWORD serial;     /**< Serial (20 bits). Not in the key: checkPoint sets it. */
    };

    /** Size in bits of the curve field. */
    static constexpr int kFieldBits = FIELD_BITS_2003;

    /** The validation point is s(sG + eK). */
    static constexpr bool kSquareSignature = true;

    /**
     * Split the raw bits of a key into fields. The serial is set to 0.
     *
     * @param pRaw The raw key value.
     * @param f Receives the fields.
     */
    static void Unpack(const RawKey &pRaw, Fields &f);

    /**
     * Join the fields of a key into raw bits. This is the opposite of Unpack.
     *
     * @param pRaw Receives the raw key value.
     * @param f The fields. The serial is not used.
     */
    static void Pack(RawKey &pRaw, const Fields &f);

    /**
     * Get the scalars of the validation: e = the intermediate signature, s = signature.
     *
     * @param f The fields.
     * @param e Receives e.
     * @param s Receives s.
     * @return false on error.
     */
    static bool verifyScalars(const Fields &f, umskt::BigNum &e, umskt::BigNum &s);

    /**
     * Do the hash check of the validation point, and set the serial.
     *
     * @param f The fields. Receives the serial.
     * @param x Coordinate x of P.
     * @param y Coordinate y of P.
     * @return true if SHA1(79 || data || P.x || P.y) gives the hash of the fields.
     */
    static bool checkPoint(Fields &f, const umskt::BigNum &x, const umskt::BigNum &y);

    /**
     * Write the fields to the debug output.
     *
     * @param f The fields.
     */
    static void describe(const Fields &f);

    /**
     * Validate a BINK2002 product key.
     *
     * @param curve Curve of the BINK.
     * @param pSerial Receives the serial of the key, if not NULL.
     * @param cdKey Product key, 25 characters with no dashes.
     * @return true if the key is valid for the curve.
     */
    static bool Verify(
            const PIDGEN3::Curve &curve,
               DWORD *pSerial,
                const char (&cdKey)[PK_LENGTH + NULL_TERMINATOR]
    );

    /**
     * Generate a BINK2002 product key.
     *
     * @param curve Curve of the BINK, with the order and the private key.
     * @param pChannelID Channel ID.
     * @param pAuthInfo AuthInfo value (10 bits).
     * @param pUpgrade Upgrade bit.
     * @param serMin Lowest serial that is accepted.
     * @param serMax Highest serial that is accepted.
     * @param pKey Receives the key: 25 characters and a terminator.
     * @return false if the curve cannot generate keys or an operation fails.
     */
    static bool Generate(
            const PIDGEN3::Curve &curve,
               DWORD pChannelID,
               DWORD pAuthInfo,
                BOOL pUpgrade,
               DWORD serMin,
               DWORD serMax,
                char (&pKey)[PK_LENGTH + NULL_TERMINATOR]
    );
};

#endif //UMSKT_BINK2002_H
