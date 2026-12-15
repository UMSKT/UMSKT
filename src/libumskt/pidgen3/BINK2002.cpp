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

#include "BINK2002.h"

/**
 * Split the raw bits of a BINK2002 (Windows Server 2003 type) product key into fields.
 *
 * Bit layout: upgrade [0], channel ID [1..10], hash [11..41],
 * signature [42..103], AuthInfo [104..113].
 */
void PIDGEN3::BINK2002::Unpack(const RawKey &pRaw, Fields &f) {
    // We're assuming that the quantity of information within the product key is at most 114 bits.
    // log2(24^25) = 114.

    // Upgrade = Bit 0
    f.upgrade = (BOOL)FIRSTNBITS(pRaw[0], 1);

    // Channel ID = Bits [1..10] -> 10 bits
    f.channelID = (DWORD)NEXTSNBITS(pRaw[0], 10, 1);

    // Hash = Bits [11..41] -> 31 bits
    f.hash = (DWORD)NEXTSNBITS(pRaw[0], 31, 11);

    // Signature = Bits [42..103] -> 62 bits
    // The quad-word signature overlaps AuthInfo in bits 104 and 105,
    // hence Microsoft employs a secret technique called: Signature = HIDWORD(Signature) >> 2 | LODWORD(Signature)
    f.signature = NEXTSNBITS(pRaw[1], 30, 10) << 32 | FIRSTNBITS(pRaw[1], 10) << 22 | NEXTSNBITS(pRaw[0], 22, 42);

    // AuthInfo = Bits [104..113] -> 10 bits
    f.authInfo = (DWORD)NEXTSNBITS(pRaw[1], 10, 40);

    f.serial = 0;
}

/**
 * Join the fields of a BINK2002 (Windows Server 2003 type) product key into raw bits.
 */
void PIDGEN3::BINK2002::Pack(RawKey &pRaw, const Fields &f) {
    // AuthInfo [113..104] <- Signature [103..42] <- Hash [41..11] <- Channel ID [10..1] <- Upgrade [0]
    pRaw[0] = FIRSTNBITS(f.signature, 22) << 42 | (QWORD)f.hash << 11 |
              (QWORD)f.channelID << 1 | (QWORD)(f.upgrade ? 1 : 0);
    pRaw[1] = FIRSTNBITS(f.authInfo, 10) << 40 | NEXTSNBITS(f.signature, 40, 22);
}

/**
 * Get the data segment of a key: channel ID and upgrade bit.
 *
 * @param f The fields.
 * @return channelID << 1 | upgrade.
 */
static DWORD dataOf(const PIDGEN3::BINK2002::Fields &f) {
    return f.channelID << 1 | (f.upgrade ? 1u : 0u);
}

/**
 * Calculate the intermediate signature e of BINK2002:
 * SHA1(5D || Channel ID || Hash || AuthInfo || 00 00), truncated to 62 bits.
 *
 * @param pData Channel ID and upgrade bit: pChannelID << 1 | pUpgrade.
 * @param pHash Hash of the key.
 * @param pAuthInfo AuthInfo value.
 * @return The intermediate signature.
 */
static QWORD intermediateSignature(DWORD pData, DWORD pHash, DWORD pAuthInfo) {
    BYTE msgDigest[SHA_DIGEST_LENGTH]{},
         msgBuffer[11]{};

    msgBuffer[0x00] = 0x5D;
    umskt::storeLE16(&msgBuffer[0x01], (WORD)pData);
    umskt::storeLE32(&msgBuffer[0x03], pHash);
    umskt::storeLE16(&msgBuffer[0x07], (WORD)pAuthInfo);
    msgBuffer[0x09] = 0x00;
    msgBuffer[0x0A] = 0x00;

    umskt::Sha1::digest(msgBuffer, 11, msgDigest);

    // As the signature is only 62 bits long at most, we have to truncate it by
    // shifting the high DWORD right 2 bits (per spec).
    return NEXTSNBITS(BYDWORD(&msgDigest[4]), 30, 2) << 32 | BYDWORD(msgDigest);
}

/**
 * Calculate SHA1(79 || Channel ID || P.x || P.y) of BINK2002.
 *
 * @param pData Channel ID and upgrade bit: pChannelID << 1 | pUpgrade.
 * @param x Coordinate x of the point.
 * @param y Coordinate y of the point.
 * @param msgDigest Receives the digest.
 */
static void hashPoint(DWORD pData, const umskt::BigNum &x, const umskt::BigNum &y,
                      BYTE (&msgDigest)[SHA_DIGEST_LENGTH]) {
    BYTE msgBuffer[SHA_MSG_LENGTH_2003]{};

    msgBuffer[0x00] = 0x79;
    umskt::storeLE16(&msgBuffer[0x01], (WORD)pData);
    x.toBytesLE(&msgBuffer[3], FIELD_BYTES_2003);
    y.toBytesLE(&msgBuffer[3 + FIELD_BYTES_2003], FIELD_BYTES_2003);

    umskt::Sha1::digest(msgBuffer, SHA_MSG_LENGTH_2003, msgDigest);
}

/**
 * Get the serial (20 bits) from the digest of hashPoint().
 *
 * @param msgDigest The digest.
 * @return The serial.
 */
static DWORD serialOf(const BYTE (&msgDigest)[SHA_DIGEST_LENGTH]) {
    return (((BYDWORD(msgDigest + 4) >> 13) << 1) | (BYDWORD(msgDigest) >> 31)) & BITMASK(20);
}

/**
 * Get the hash (31 bits) from the digest of hashPoint().
 *
 * @param msgDigest The digest.
 * @return The hash.
 */
static DWORD hashOf(const BYTE (&msgDigest)[SHA_DIGEST_LENGTH]) {
    return BYDWORD(msgDigest) & BITMASK(31);
}

/**
 * Get the scalars of the validation: e = the intermediate signature, s = signature.
 */
bool PIDGEN3::BINK2002::verifyScalars(const Fields &f, umskt::BigNum &e, umskt::BigNum &s) {
    // e = SHA1(5D || Channel ID || Hash || AuthInfo || 00 00)
    e = umskt::BigNum::fromUint64(intermediateSignature(dataOf(f), f.hash, f.authInfo));
    s = umskt::BigNum::fromUint64(f.signature);
    return e.ok() && s.ok();
}

/**
 * Do the hash check of the validation point, and set the serial.
 */
bool PIDGEN3::BINK2002::checkPoint(Fields &f, const umskt::BigNum &x, const umskt::BigNum &y) {
    // compHash = SHA1(79 || Channel ID || p.x || p.y)
    BYTE msgDigest[SHA_DIGEST_LENGTH]{};
    hashPoint(dataOf(f), x, y, msgDigest);
    f.serial = serialOf(msgDigest);
    return hashOf(msgDigest) == f.hash;
}

/**
 * Write the fields to the debug output.
 */
void PIDGEN3::BINK2002::describe(const Fields &f) {
    UMSKT::debugf("   Upgrade: 0x%08x\n", (unsigned)f.upgrade);
    UMSKT::debugf("Channel ID: 0x%08x\n", (unsigned)f.channelID);
    UMSKT::debugf("      Hash: 0x%08x\n", (unsigned)f.hash);
    UMSKT::debugf(" Signature: 0x%08llx\n", (unsigned long long)f.signature);
    UMSKT::debugf("  AuthInfo: 0x%08x\n", (unsigned)f.authInfo);
    UMSKT::debugf("    Serial: %06u\n", (unsigned)f.serial);
}

/**
 * Validate a Windows Server 2003-like product key.
 */
bool PIDGEN3::BINK2002::Verify(
        const PIDGEN3::Curve &curve,
           DWORD *pSerial,
            const char (&cdKey)[PK_LENGTH + NULL_TERMINATOR]
) {
    Fields f{};
    bool valid = Scheme::Verify(curve, cdKey, &f);
    if (pSerial != nullptr) {
        *pSerial = f.serial;
    }
    return valid;
}

/**
 * Generate a Windows Server 2003-like product key.
 *
 * Scalars: c = random multiplier, e = intermediate signature, s = signature,
 * n = order of G, k = private key. Points: G = generator, R = cG,
 * K = public key.
 *
 * Equation:
 *  s(sG + eK) = R (mod p)
 *  K = kG and R = cG: s(s + ek)G = cG (mod p)
 *  G cancels out, the scalar arithmetic shrinks to order n:
 *  s(s + ek) = c (mod n)
 *  s² + (ek)s - c = 0 (mod n), a quadratic equation in s:
 *  s = (-ek ± √((ek)² + 4c)) / 2 (mod n)
 */
bool PIDGEN3::BINK2002::Generate(
        const PIDGEN3::Curve &curve,
           DWORD pChannelID,
           DWORD pAuthInfo,
            BOOL pUpgrade,
           DWORD serMin,
           DWORD serMax,
            char (&pKey)[PK_LENGTH + NULL_TERMINATOR]
) {
    Fields f{pUpgrade, pChannelID, 0, 0, pAuthInfo, 0};
    const DWORD pData = dataOf(f);
    umskt::BigNum c4, e, s;

    // The attempt step: hash R, check the serial range, solve the quadratic
    // equation for s, and accept a square root with a signature of 62 bits or less.
    return search(curve, f, pKey, [&](const umskt::BigNum &c, const umskt::BigNum &x,
                                      const umskt::BigNum &y, Fields &out) {
        // digest = SHA1(79 || Channel ID || R.x || R.y)
        BYTE msgDigest[SHA_DIGEST_LENGTH]{};
        hashPoint(pData, x, y, msgDigest);

        // Derive serial value from byte digest and do bounds checks.
        // This is important in some cases since serial can technically exceed 999999, affecting the derived Channel ID.
        out.serial = serialOf(msgDigest);
        if (out.serial < serMin || out.serial > serMax) {
            return Attempt::Skip;
        }
        out.hash = hashOf(msgDigest);

        // e = SHA1(5D || Channel ID || Hash || AuthInfo || 00 00)
        e = umskt::BigNum::fromUint64(intermediateSignature(pData, out.hash, out.authInfo));

        // e = ek (mod n); s = (ek)² (mod n)
        if (!e.modMul(curve.privateKey, curve.order)) {
            return Attempt::Fail;
        }
        s = e;
        if (!s.modSqr(curve.order)) {
            return Attempt::Fail;
        }

        // s += 4c. c4 is a copy: c stays the scalar of R for the next step.
        c4 = c;
        if (!c4.shiftLeft(2) || !s.add(c4)) {
            return Attempt::Fail;
        }

        // Around half of numbers modulo a prime are not squares, so the square
        // root fails about half of the times. Then the next candidate is used.
        // s = √((ek)² + 4c (mod n))
        bool noSquare = !s.modSqrt(curve.order);

        // s = -ek + √((ek)² + 4c) (mod n)
        if (!s.modSub(e, curve.order)) {
            return Attempt::Fail;
        }

        // If s is odd, add order to it. The order is a prime, so it can't be even.
        // s = -ek + √((ek)² + 4c) + n
        if (s.isOdd() && !s.add(curve.order)) {
            return Attempt::Fail;
        }

        // s /= 2 (s >>= 1)
        if (!s.shiftRight1()) {
            return Attempt::Fail;
        }

        // Low 64 bits only. The scalar is wider than this field, and the
        // destination is an 8-byte QWORD. The signature can't be longer than
        // 62 bits, else it overlaps the AuthInfo segment next to it.
        out.signature = s.low64();
        return (out.signature <= BITMASK(62) && !noSquare) ? Attempt::Accept : Attempt::Retry;
    });
}
