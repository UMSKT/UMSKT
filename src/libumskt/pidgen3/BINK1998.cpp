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
 * Bit layout: upgrade [0], serial [1..30], hash [31..58], signature [59..].
 *
 * @param pRaw The raw key value, 2 quad-words, least significant first.
 * @param pUpgrade Receives the upgrade bit.
 * @param pSerial Receives the 30-bit serial.
 * @param pHash Receives the 28-bit hash.
 * @param pSignature Receives the signature.
 */
void PIDGEN3::BINK1998::Unpack(
        QWORD (&pRaw)[2],
         BOOL &pUpgrade,
        DWORD &pSerial,
        DWORD &pHash,
        QWORD &pSignature
) {
    // We're assuming that the quantity of information within the product key is at most 114 bits.
    // log2(24^25) = 114.

    // Upgrade = Bit 0
    pUpgrade = FIRSTNBITS(pRaw[0], 1);

    // Serial = Bits [1..30] -> 30 bits
    pSerial = NEXTSNBITS(pRaw[0], 30, 1);

    // Hash = Bits [31..58] -> 28 bits
    pHash = NEXTSNBITS(pRaw[0], 28, 31);

    // Signature = Bits [59..113] -> 56 bits
    pSignature = FIRSTNBITS(pRaw[1], 51) << 5 | NEXTSNBITS(pRaw[0], 5, 59);
}

/**
 * Join the fields of a BINK1998 (Windows XP type) product key into raw bits.
 *
 * This is the opposite of Unpack.
 *
 * @param pRaw Receives the raw key value, 2 quad-words, least significant first.
 * @param pUpgrade The upgrade bit.
 * @param pSerial The 30-bit serial.
 * @param pHash The 28-bit hash.
 * @param pSignature The signature.
 */
void PIDGEN3::BINK1998::Pack(
        QWORD (&pRaw)[2],
         BOOL pUpgrade,
        DWORD pSerial,
        DWORD pHash,
        QWORD pSignature
) {
    // The quantity of information the key provides is 114 bits.
    // We're storing it in 2 64-bit quad-words with 14 trailing bits.
    // 64 * 2 = 128

    // Signature [114..59] <- Hash [58..31] <- Serial [30..1] <- Upgrade [0]
    pRaw[0] = FIRSTNBITS(pSignature, 5) << 59 | FIRSTNBITS(pHash, 28) << 31 | pSerial << 1 | pUpgrade;
    pRaw[1] = NEXTSNBITS(pSignature, 51, 5);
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

    memcpy(&msgBuffer[0], &pData, 4);
    x.toBytesLE(&msgBuffer[4], FIELD_BYTES);
    y.toBytesLE(&msgBuffer[4 + FIELD_BYTES], FIELD_BYTES);

    // hash = SHA1(pSerial || P.x || P.y)
    umskt::Sha1::digest(msgBuffer, SHA_MSG_LENGTH_XP, msgDigest);

    // Translate the byte digest into a 32-bit integer and truncate it to 28 bits.
    return BYDWORD(msgDigest) >> 4 & BITMASK(28);
}

/**
 * Validate a Windows XP-like product key.
 */
bool PIDGEN3::BINK1998::Verify(
        const PIDGEN3::Curve &curve,
        const char (&pKey)[PK_LENGTH + NULL_TERMINATOR]
) {
    QWORD pRaw[2]{},
          pSignature;

    DWORD pData,
          pSerial,
          pHash;

    BOOL  pUpgrade;

    // Convert Base24 CD-key to bytecode.
    PIDGEN3::unbase24((BYTE *)pRaw, pKey);

    // Extract RPK, hash and signature from bytecode.
    Unpack(pRaw, pUpgrade, pSerial, pHash, pSignature);

    UMSKT::debugf("Validation results:\n");
    UMSKT::debugf("   Upgrade: 0x%08x\n", (unsigned)pUpgrade);
    UMSKT::debugf("    Serial: 0x%08x\n", (unsigned)pSerial);
    UMSKT::debugf("      Hash: 0x%08x\n", (unsigned)pHash);
    UMSKT::debugf(" Signature: 0x%08llx\n", (unsigned long long)pSignature);
    UMSKT::debugf("\n");

    pData = pSerial << 1 | pUpgrade;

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
     *  P = sG + eK
     *
     */

    umskt::BigNum e = umskt::BigNum::fromBytesLE((BYTE *)&pHash, sizeof(pHash)),
                  s = umskt::BigNum::fromBytesLE((BYTE *)&pSignature, sizeof(pSignature)),
                  x, y;

    umskt::EcPoint t(curve.curve), p(curve.curve);

    // t = sG
    UMSKT::setProgressLabel("s*G");
    UMSKT::setEcProgressPhase(UMSKT_PROGRESS_VERIFY);
    bool ok = t.multiply(curve.generator, s);

    // P = eK
    UMSKT::setProgressLabel("e*K");
    ok = ok && p.multiply(curve.publicKey, e);
    UMSKT::setProgressLabel(NULL);

    // P += t; x = P.x; y = P.y
    ok = ok && p.add(t, p) && p.getAffine(x, y);
    if (!ok) {
        return false;
    }

    // If the computed hash checks out, the key is valid.
    return hashPoint(pData, x, y) == pHash;
}

/**
 * Generate a Windows XP-like product key.
 */
bool PIDGEN3::BINK1998::Generate(
        const PIDGEN3::Curve &curve,
           DWORD pSerial,
            BOOL pUpgrade,
            char (&pKey)[PK_LENGTH + NULL_TERMINATOR]
) {
    if (!curve.canGenerate()) {
        return false;
    }

    QWORD pRaw[2]{},
          pSignature = 0;

    // Data segment of the RPK.
    DWORD pData = pSerial << 1 | pUpgrade;
    int tries = 0;

    // keys.json holds k with K = kG. Verify computes P = sG + eK, so
    // P = R needs s = c - ek (mod n): the signature uses n - k.
    umskt::BigNum negKey(curve.order);
    if (!negKey.sub(curve.privateKey)) {
        return false;
    }

    // One random scalar. Further candidates are c+1, c+2, ... so each extra
    // attempt adds G instead of multiplying the curve again. About 1 in 512
    // signatures fit in 55 bits, and a 386 cannot afford hundreds of multiplications.
    umskt::BigNum c = umskt::BigNum::random(FIELD_BITS), s, x, y;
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

        // x = R.x; y = R.y; pHash = SHA1(pSerial || R.x || R.y)
        if (!r.getAffine(x, y)) {
            return false;
        }
        DWORD pHash = hashPoint(pData, x, y);

        /*
         *
         * Scalars:
         *  c = Random multiplier
         *  e = Hash
         *  s = Signature
         *  n = Order of G
         *  k = Private Key from keys.json (K = kG)
         *
         * Points:
         *  G(x, y) = Generator (Base Point)
         *  R(x, y) = Random derivative of the generator
         *  K(x, y) = Public Key
         *
         * We need to find the signature s that satisfies the equation with a given hash:
         *  P = sG + eK = R
         *  s = c - ek = (n - k)e + c (mod n)
         */

        // s = (n - k)e + c (mod n)
        s = negKey;
        if (!s.mulWord(pHash) || !s.modAdd(c, curve.order)) {
            return false;
        }

        // Low 64 bits only. The scalar is wider than this field, and the
        // destination is an 8-byte QWORD.
        pSignature = s.low64();
        tries++;
        UMSKT::reportProgress(UMSKT_PROGRESS_GEN, (unsigned)tries, 4096u);

        // Pack product key.
        Pack(pRaw, pUpgrade, pSerial, pHash, pSignature);

        if (!(tries < 4096 && pSignature > BITMASK(55))) {
            UMSKT::debugf("Generation results:\n");
            UMSKT::debugf("   Upgrade: 0x%08x\n", (unsigned)pUpgrade);
            UMSKT::debugf("    Serial: 0x%08x\n", (unsigned)pSerial);
            UMSKT::debugf("      Hash: 0x%08x\n", (unsigned)pHash);
            UMSKT::debugf(" Signature: 0x%08llx\n", (unsigned long long)pSignature);
            UMSKT::debugf("\n");
        } else if (!r.add(r, curve.generator) || !c.addWord(1)) {
            return false;
        }
    } while (tries < 4096 && pSignature > BITMASK(55));
    // ↑ ↑ ↑
    // The signature can't be longer than 55 bits, else it will
    // make the CD-key longer than 25 characters.

    // Convert bytecode to Base24 CD-key.
    base24(pKey, (BYTE *)pRaw);
    return pSignature <= BITMASK(55);
}
