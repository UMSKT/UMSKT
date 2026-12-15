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
 * @FileCreated by Neo on 6/24/2023
 * @Maintainer Neo
 */

#ifndef UMSKT_PIDGEN3_H
#define UMSKT_PIDGEN3_H

#include "../libumskt.h"
#include "../../crypto/crypto.h"

class PIDGEN3 {
public:
    /** The raw value of a product key: 2 quad-words, least significant first. */
    typedef QWORD RawKey[2];

    template <class D>
    class Scheme;
    class BINK1998;
    class BINK2002;

    /**
     * The elliptic curve, the generator G, the public key K, the order n of G
     * and the private key k of one BINK.
     */
    class Curve {
    public:
        /**
         * Load the curve parameters from decimal strings, and check that G
         * and K are on the curve.
         *
         * @param p Prime of the field.
         * @param a Curve coefficient a.
         * @param b Curve coefficient b.
         * @param gx Coordinate x of the generator G.
         * @param gy Coordinate y of the generator G.
         * @param kx Coordinate x of the public key K.
         * @param ky Coordinate y of the public key K.
         * @param n Order of G. NULL or empty if not known: the curve can then only validate keys.
         * @param k Private key. NULL or empty if not known: the curve can then only validate keys.
         * @return false if a value is not valid or a point is not on the curve.
         */
        bool load(const char *p, const char *a, const char *b,
                  const char *gx, const char *gy,
                  const char *kx, const char *ky,
                  const char *n, const char *k);

        /**
         * Tell if the curve can generate keys.
         *
         * @return true if the order and the private key are loaded.
         */
        bool canGenerate() const;

        umskt::EllipticCurve curve;
        umskt::EcPoint generator;
        umskt::EcPoint publicKey;
        umskt::BigNum order;
        umskt::BigNum privateKey;
    };

    // key.cpp
    static constexpr char pKeyCharset[] = "BCDFGHJKMPQRTVWXY2346789";
    static void unbase24(BYTE *byteSeq, const char *cdKey);
    static void base24(char *cdKey, BYTE *byteSeq);

    /**
     * Convert a Base24 product key to the raw key value.
     *
     * @param raw Receives the value: raw[0] is the low 64 bits, raw[1] the high 64 bits.
     * @param cdKey Product key. Dashes are ignored.
     */
    static void unbase24(QWORD (&raw)[2], const char *cdKey);

    /**
     * Convert a raw key value to a Base24 product key.
     *
     * @param cdKey Receives 25 key characters and a terminator.
     * @param raw The value: raw[0] is the low 64 bits, raw[1] the high 64 bits.
     */
    static void base24(char *cdKey, const QWORD (&raw)[2]);
};

#endif //UMSKT_PIDGEN3_H
