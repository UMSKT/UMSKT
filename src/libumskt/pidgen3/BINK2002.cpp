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
 *
 * @param pRaw The raw key value, 2 quad-words, least significant first.
 * @param pUpgrade Receives the upgrade bit.
 * @param pChannelID Receives the 10-bit channel ID.
 * @param pHash Receives the 31-bit hash.
 * @param pSignature Receives the 62-bit signature.
 * @param pAuthInfo Receives the 10-bit AuthInfo value.
 */
void PIDGEN3::BINK2002::Unpack(
        QWORD (&pRaw)[2],
         BOOL &pUpgrade,
        DWORD &pChannelID,
        DWORD &pHash,
        QWORD &pSignature,
        DWORD &pAuthInfo
) {
    // We're assuming that the quantity of information within the product key is at most 114 bits.
    // log2(24^25) = 114.

    // Upgrade = Bit 0
    pUpgrade = FIRSTNBITS(pRaw[0], 1);

    // Channel ID = Bits [1..10] -> 10 bits
    pChannelID = NEXTSNBITS(pRaw[0], 10, 1);

    // Hash = Bits [11..41] -> 31 bits
    pHash = NEXTSNBITS(pRaw[0], 31, 11);

    // Signature = Bits [42..103] -> 62 bits
    // The quad-word signature overlaps AuthInfo in bits 104 and 105,
    // hence Microsoft employs a secret technique called: Signature = HIDWORD(Signature) >> 2 | LODWORD(Signature)
    pSignature = NEXTSNBITS(pRaw[1], 30, 10) << 32 | FIRSTNBITS(pRaw[1], 10) << 22 | NEXTSNBITS(pRaw[0], 22, 42);

    // AuthInfo = Bits [104..113] -> 10 bits
    pAuthInfo = NEXTSNBITS(pRaw[1], 10, 40);
}

/**
 * Join the fields of a BINK2002 (Windows Server 2003 type) product key into raw bits.
 *
 * This is the opposite of Unpack.
 *
 * @param pRaw Receives the raw key value, 2 quad-words, least significant first.
 * @param pUpgrade The upgrade bit.
 * @param pChannelID The 10-bit channel ID.
 * @param pHash The 31-bit hash.
 * @param pSignature The 62-bit signature.
 * @param pAuthInfo The 10-bit AuthInfo value.
 */
void PIDGEN3::BINK2002::Pack(
        QWORD (&pRaw)[2],
         BOOL pUpgrade,
        DWORD pChannelID,
        DWORD pHash,
        QWORD pSignature,
        DWORD pAuthInfo
) {
    // AuthInfo [113..104] <- Signature [103..42] <- Hash [41..11] <- Channel ID [10..1] <- Upgrade [0]
    pRaw[0] = FIRSTNBITS(pSignature, 22) << 42 | (QWORD)pHash << 11 | pChannelID << 1 | pUpgrade;
    pRaw[1] = FIRSTNBITS(pAuthInfo, 10) << 40 | NEXTSNBITS(pSignature, 40, 22);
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
    msgBuffer[0x01] = (pData & 0x00FF);
    msgBuffer[0x02] = (pData & 0xFF00) >> 8;
    msgBuffer[0x03] = (pHash & 0x000000FF);
    msgBuffer[0x04] = (pHash & 0x0000FF00) >> 8;
    msgBuffer[0x05] = (pHash & 0x00FF0000) >> 16;
    msgBuffer[0x06] = (pHash & 0xFF000000) >> 24;
    msgBuffer[0x07] = (pAuthInfo & 0x00FF);
    msgBuffer[0x08] = (pAuthInfo & 0xFF00) >> 8;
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
    msgBuffer[0x01] = (pData & 0x00FF);
    msgBuffer[0x02] = (pData & 0xFF00) >> 8;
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
 * Validate a Windows Server 2003-like product key.
 */
bool PIDGEN3::BINK2002::Verify(
        const PIDGEN3::Curve &curve,
           DWORD *pSerial,
            const char (&cdKey)[PK_LENGTH + NULL_TERMINATOR]
) {
    QWORD bKey[2]{},
          pSignature = 0;

    DWORD pData,
          pChannelID,
          pHash,
          pAuthInfo;

    BOOL  pUpgrade;

    // Convert Base24 CD-key to bytecode.
    unbase24((BYTE *)bKey, cdKey);

    // Extract product key segments from bytecode.
    Unpack(bKey, pUpgrade, pChannelID, pHash, pSignature, pAuthInfo);

    pData = pChannelID << 1 | pUpgrade;

    // e = SHA1(5D || Channel ID || Hash || AuthInfo || 00 00)
    QWORD iSignature = intermediateSignature(pData, pHash, pAuthInfo);

    /*
     *
     * Scalars:
     *  e = Hash
     *  s = Schnorr Signature
     *
     * Points:
     *  G(x, y) = Generator (Base Point)
     *  K(x, y) = Public Key
     *
     * Equation:
     *  P = s(sG + eK)
     *
     */

    umskt::BigNum e = umskt::BigNum::fromBytesLE((BYTE *)&iSignature, sizeof(iSignature)),
                  s = umskt::BigNum::fromBytesLE((BYTE *)&pSignature, sizeof(pSignature)),
                  x, y;

    umskt::EcPoint p(curve.curve), t(curve.curve);

    // t = sG
    UMSKT::setProgressLabel("s*G");
    UMSKT::setEcProgressPhase(UMSKT_PROGRESS_VERIFY);
    bool ok = t.multiply(curve.generator, s);

    // p = eK
    UMSKT::setProgressLabel("e*K");
    ok = ok && p.multiply(curve.publicKey, e);

    // p += t
    ok = ok && p.add(t, p);

    // p *= s
    UMSKT::setProgressLabel("s*P");
    ok = ok && p.multiply(p, s);
    UMSKT::setProgressLabel(NULL);

    // x = p.x; y = p.y;
    ok = ok && p.getAffine(x, y);
    if (!ok) {
        return false;
    }

    // compHash = SHA1(79 || Channel ID || p.x || p.y)
    BYTE msgDigest[SHA_DIGEST_LENGTH]{};
    hashPoint(pData, x, y, msgDigest);

    DWORD serial = serialOf(msgDigest);
    if (pSerial != nullptr) *pSerial = serial;

    UMSKT::debugf("Validation results:\n");
    UMSKT::debugf("   Upgrade: 0x%08x\n", (unsigned)pUpgrade);
    UMSKT::debugf("Channel ID: 0x%08x\n", (unsigned)pChannelID);
    UMSKT::debugf("      Hash: 0x%08x\n", (unsigned)pHash);
    UMSKT::debugf(" Signature: 0x%08llx\n", (unsigned long long)pSignature);
    UMSKT::debugf("  AuthInfo: 0x%08x\n", (unsigned)pAuthInfo);
    UMSKT::debugf("    Serial: %06u\n", (unsigned)serial);
    UMSKT::debugf("\n");

    // Translate the byte digest into a 32-bit integer - this is our computed hash.
    // Truncate the hash to 31 bits.
    DWORD compHash = BYDWORD(msgDigest) & BITMASK(31);

    // If the computed hash checks out, the key is valid.
    return compHash == pHash;
}

/**
 * Generate a Windows Server 2003-like product key.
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
    if (!curve.canGenerate()) {
        return false;
    }

    QWORD pRaw[2]{},
          pSignature = 0;
    int tries = 0;

    // Data segment of the RPK.
    DWORD pData = pChannelID << 1 | pUpgrade;

    bool noSquare = true;
    bool serialInRange = false;

    // One random scalar. Further candidates are c+1, c+2, ... so each extra
    // attempt adds G instead of multiplying the curve again.
    umskt::BigNum c = umskt::BigNum::random(FIELD_BITS_2003), c4, e, s, x, y;
    umskt::EcPoint r(curve.curve);
    unsigned mul_bits = (unsigned)c.numBits();
    if (mul_bits == 0) {
        mul_bits = 1;
    }
    UMSKT::setProgressLabel("R=c*G");
    UMSKT::setEcProgressPhase(UMSKT_PROGRESS_MUL);
    UMSKT::reportProgress(UMSKT_PROGRESS_MUL, 0, mul_bits);
    UMSKT::setMulProgress(1);
    bool ok = r.multiply(curve.generator, c);
    UMSKT::setMulProgress(0);
    UMSKT::setProgressLabel(NULL);
    if (!ok) {
        return false;
    }
    UMSKT::reportProgress(UMSKT_PROGRESS_GEN, 0, 4096u);

    do {
        UMSKT::reportProgress(UMSKT_PROGRESS_GEN, (unsigned)tries + 1u, 4096u);

        // x = R.x; y = R.y; digest = SHA1(79 || Channel ID || R.x || R.y)
        if (!r.getAffine(x, y)) {
            return false;
        }
        BYTE msgDigest[SHA_DIGEST_LENGTH]{};
        hashPoint(pData, x, y, msgDigest);

        // Derive serial value from byte digest and do bounds checks.
        // This is important in some cases since serial can technically exceed 999999, affecting the derived Channel ID.
        DWORD serial = serialOf(msgDigest);
        serialInRange = (serial >= serMin) && (serial <= serMax);
        if (!serialInRange) {
            noSquare = true;
            tries++;
            UMSKT::reportProgress(UMSKT_PROGRESS_GEN, (unsigned)tries, 4096u);
            if (tries < 4096 && (!r.add(r, curve.generator) || !c.addWord(1))) {
                return false;
            }
            continue;
        }

        // Translate the byte digest into a 32-bit integer - this is our computed hash.
        // Truncate the hash to 31 bits.
        DWORD pHash = BYDWORD(msgDigest) & BITMASK(31);

        // e = SHA1(5D || Channel ID || Hash || AuthInfo || 00 00)
        QWORD iSignature = intermediateSignature(pData, pHash, pAuthInfo);
        e = umskt::BigNum::fromBytesLE((BYTE *)&iSignature, sizeof(iSignature));

        /*
         *
         * Scalars:
         *  c = Random multiplier
         *  e = Intermediate Signature
         *  s = Signature
         *  n = Order of G
         *  k = Private Key
         *
         * Points:
         *  G(x, y) = Generator (Base Point)
         *  R(x, y) = Random derivative of the generator
         *  K(x, y) = Public Key
         *
         * Equation:
         *  s(sG + eK) = R (mod p)
         *  ↓ K = kG; R = cG ↓
         *
         *  s(sG + ekG) = cG (mod p)
         *  s(s + ek)G = cG (mod p)
         *  ↓ G cancels out, the scalar arithmetic shrinks to order n ↓
         *
         *  s(s + ek) = c (mod n)
         *  s² + (ek)s - c = 0 (mod n)
         *  ↓ This is a quadratic equation in respect to the signature ↓
         *
         *  s = (-ek ± √((ek)² + 4c)) / 2 (mod n)
         */

        // e = ek (mod n); s = (ek)² (mod n)
        if (!e.modMul(curve.privateKey, curve.order)) {
            return false;
        }
        s = e;
        if (!s.modSqr(curve.order)) {
            return false;
        }

        // s += 4c. c4 is a copy: c stays the scalar of R for the next step.
        c4 = c;
        if (!c4.shiftLeft(2) || !s.add(c4)) {
            return false;
        }

        // Around half of numbers modulo a prime are not squares, so the square
        // root fails about half of the times. Then the next candidate is used.
        // s = √((ek)² + 4c (mod n))
        noSquare = !s.modSqrt(curve.order);

        // s = -ek + √((ek)² + 4c) (mod n)
        if (!s.modSub(e, curve.order)) {
            return false;
        }

        // If s is odd, add order to it. The order is a prime, so it can't be even.
        // s = -ek + √((ek)² + 4c) + n
        if (s.isOdd() && !s.add(curve.order)) {
            return false;
        }

        // s /= 2 (s >>= 1)
        if (!s.shiftRight1()) {
            return false;
        }

        // Low 64 bits only. The scalar is wider than this field, and the
        // destination is an 8-byte QWORD.
        pSignature = s.low64();
        tries++;
        UMSKT::reportProgress(UMSKT_PROGRESS_GEN, (unsigned)tries, 4096u);

        // Pack product key.
        Pack(pRaw, pUpgrade, pChannelID, pHash, pSignature, pAuthInfo);

        if (!(tries < 4096 && (pSignature > BITMASK(62) || noSquare || !serialInRange))) {
            UMSKT::debugf("Generation results:\n");
            UMSKT::debugf("   Upgrade: 0x%08x\n", (unsigned)pUpgrade);
            UMSKT::debugf("Channel ID: 0x%08x\n", (unsigned)pChannelID);
            UMSKT::debugf("      Hash: 0x%08x\n", (unsigned)pHash);
            UMSKT::debugf(" Signature: 0x%08llx\n", (unsigned long long)pSignature);
            UMSKT::debugf("  AuthInfo: 0x%08x\n", (unsigned)pAuthInfo);
            UMSKT::debugf("    Serial: %06u\n", (unsigned)serial);
            UMSKT::debugf("\n");
        } else if (!r.add(r, curve.generator) || !c.addWord(1)) {
            return false;
        }
    } while (tries < 4096 && (pSignature > BITMASK(62) || noSquare || !serialInRange));
    // ↑ ↑ ↑
    // The signature can't be longer than 62 bits, else it will
    // overlap with the AuthInfo segment next to it.

    // Convert bytecode to Base24 CD-key.
    base24(pKey, (BYTE *)pRaw);
    return pSignature <= BITMASK(62) && !noSquare && serialInRange;
}
