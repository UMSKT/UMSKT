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
 * @FileCreated by Andrew on 01/06/2023
 * @Maintainer Andrew
 *
  * @History {
 *   Algorithm was initially written and open sourced by z22
 *   and uploaded to GitHub by TheMCHK in August of 2019
 *
 *   Endermanch (Andrew) rewrote the algorithm in May of 2023
 * }
 */

#include "BINK1998.h"

/**
 * Split the raw bits of a BINK1998 (Windows XP type) product key into fields.
 *
 * Bit layout: upgrade [0], serial [1..30], hash [31..58], signature [59..113].
 */
void PIDGEN3::BINK1998::Unpack(const RawKey &pRaw, Fields &f) {
    // We're assuming that the quantity of information within the product key is at most 114 bits.
    // log2(24^25) = 114.

    // Upgrade = Bit 0
    f.upgrade = (BOOL)FIRSTNBITS(pRaw[0], 1);

    // Serial = Bits [1..30] -> 30 bits
    f.serial = (DWORD)NEXTSNBITS(pRaw[0], 30, 1);

    // Hash = Bits [31..58] -> 28 bits
    f.hash = (DWORD)NEXTSNBITS(pRaw[0], 28, 31);

    // Signature = Bits [59..113] -> 56 bits
    f.signature = FIRSTNBITS(pRaw[1], 51) << 5 | NEXTSNBITS(pRaw[0], 5, 59);
}

/**
 * Join the fields of a BINK1998 (Windows XP type) product key into raw bits.
 */
void PIDGEN3::BINK1998::Pack(RawKey &pRaw, const Fields &f) {
    // The quantity of information the key provides is 114 bits.
    // We're storing it in 2 64-bit quad-words with 14 trailing bits.
    // 64 * 2 = 128

    // Signature [114..59] <- Hash [58..31] <- Serial [30..1] <- Upgrade [0]
    pRaw[0] = FIRSTNBITS(f.signature, 5) << 59 | FIRSTNBITS(f.hash, 28) << 31 |
              (QWORD)f.serial << 1 | (QWORD)(f.upgrade ? 1 : 0);
    pRaw[1] = NEXTSNBITS(f.signature, 51, 5);
}

/**
 * Assemble the SHA-1 message of BINK1998 (pData || P.x || P.y) and return
 * the 28-bit hash of it.
 *
 * @param pData Serial and upgrade bit: pSerial << 1 | pUpgrade.
 * @param x Coordinate x of the point.
 * @param y Coordinate y of the point.
 * @return The hash: bits 4 to 31 of the first digest word.
 */
static DWORD hashPoint(DWORD pData, const umskt::BigNum &x, const umskt::BigNum &y) {
    BYTE msgDigest[SHA_DIGEST_LENGTH]{},
         msgBuffer[SHA_MSG_LENGTH_XP]{};

    umskt::storeLE32(&msgBuffer[0], pData);
    x.toBytesLE(&msgBuffer[4], FIELD_BYTES);
    y.toBytesLE(&msgBuffer[4 + FIELD_BYTES], FIELD_BYTES);

    // hash = SHA1(pSerial || P.x || P.y)
    umskt::Sha1::digest(msgBuffer, SHA_MSG_LENGTH_XP, msgDigest);

    // Translate the byte digest into a 32-bit integer and truncate it to 28 bits.
    return BYDWORD(msgDigest) >> 4 & BITMASK(28);
}

/**
 * Get the data segment of a key: serial and upgrade bit.
 *
 * @param f The fields.
 * @return serial << 1 | upgrade.
 */
static DWORD dataOf(const PIDGEN3::BINK1998::Fields &f) {
    return f.serial << 1 | (f.upgrade ? 1u : 0u);
}

/**
 * Get the scalars of the validation: e = hash, s = signature.
 */
bool PIDGEN3::BINK1998::verifyScalars(const Fields &f, umskt::BigNum &e, umskt::BigNum &s) {
    e = umskt::BigNum::fromUint64(f.hash);
    s = umskt::BigNum::fromUint64(f.signature);
    return e.ok() && s.ok();
}

/**
 * Do the hash check of the validation point. If the computed hash is the
 * hash of the key, the key is valid.
 */
bool PIDGEN3::BINK1998::checkPoint(Fields &f, const umskt::BigNum &x, const umskt::BigNum &y) {
    return hashPoint(dataOf(f), x, y) == f.hash;
}

/**
 * Write the fields to the debug output.
 */
void PIDGEN3::BINK1998::describe(const Fields &f) {
    UMSKT::debugf("   Upgrade: 0x%08x\n", (unsigned)f.upgrade);
    UMSKT::debugf("    Serial: 0x%08x\n", (unsigned)f.serial);
    UMSKT::debugf("      Hash: 0x%08x\n", (unsigned)f.hash);
    UMSKT::debugf(" Signature: 0x%08llx\n", (unsigned long long)f.signature);
}

/**
 * Generate a Windows XP-like product key.
 *
 * Scalars: c = random multiplier, e = hash, s = signature, n = order of G,
 * k = private key from keys.json (K = kG). Points: G = generator,
 * R = cG, K = public key.
 *
 * The signature s must satisfy P = sG + eK = R, so
 * s = c - ek = (n - k)e + c (mod n).
 */
bool PIDGEN3::BINK1998::Generate(
        const PIDGEN3::Curve &curve,
           DWORD pSerial,
            BOOL pUpgrade,
            char (&pKey)[PK_LENGTH + NULL_TERMINATOR]
) {
    // keys.json holds k with K = kG. Verify computes P = sG + eK, so
    // P = R needs s = c - ek (mod n): the signature uses n - k.
    umskt::BigNum negKey(curve.order), s;
    if (!curve.canGenerate() || !negKey.sub(curve.privateKey)) {
        return false;
    }

    Fields f{pUpgrade, pSerial, 0, 0};
    const DWORD pData = dataOf(f);

    // The attempt step: hash R, sign, and accept a signature of 55 bits or less.
    // About 1 in 512 signatures fit in 55 bits.
    return search(curve, f, pKey, [&](const umskt::BigNum &c, const umskt::BigNum &x,
                                      const umskt::BigNum &y, Fields &out) {
        // hash = SHA1(pSerial || R.x || R.y)
        out.hash = hashPoint(pData, x, y);

        // s = (n - k)e + c (mod n)
        s = negKey;
        if (!s.mulWord(out.hash) || !s.modAdd(c, curve.order)) {
            return Attempt::Fail;
        }

        // Low 64 bits only. The scalar is wider than this field, and the
        // destination is an 8-byte QWORD. The signature can't be longer
        // than 55 bits, else the key is longer than 25 characters.
        out.signature = s.low64();
        return out.signature <= BITMASK(55) ? Attempt::Accept : Attempt::Retry;
    });
}
