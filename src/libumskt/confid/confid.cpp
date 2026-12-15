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
 * @FileCreated by WitherOrNot on 06/02/2023
 * @Maintainer WitherOrNot
 *
 * @History {
 *  This algorithm was provided to the UMSKT project by diamondggg
 *  the history provided by diamondggg is that they are the originator of the code
 *  and was created in tandem with an acquaintance who knows number theory.
 *  The file dates suggest this code was written sometime in 2017/2018
 * }
 */

#include "confid.h"
#include "confid_math.h"

using namespace umskt::confid;

namespace {

/**
 * Find if a mode puts the byte 0x79 before the SHA-1 message in Mix and Unmix.
 *
 * @param mode The mode.
 * @return true for Office 2003, Office 2007 and Office Access.
 */
bool mixHasPrefix(ConfidMode mode) {
    return mode == ConfidMode::Office2K3 || mode == ConfidMode::Office2K7 || mode == ConfidMode::OfficeAcc;
}

/**
 * Add the mod-7 check digit to a product ID segment.
 *
 * @param pid The 6-digit segment.
 * @return The 7-digit value: pid * 10 + check digit.
 */
DWORD calculateCheckDigit(DWORD pid) {
    DWORD i = 0, j = 0, k = 0;
    for (j = pid; j; i += k) {
        k = j % 10;
        j /= 10;
    }
    return ((10 * pid) - (i % 7)) + 7;
}

/**
 * Rotate a 32-bit value to the left.
 *
 * @param x The value.
 * @param shift The number of bits, 1 to 31.
 * @return The rotated value.
 */
DWORD rol(DWORD x, int shift) {
    return (x << shift) | (x >> (32 - shift));
}

/**
 * Calculate SHA-1 of one 64-byte block that already has its padding.
 *
 * @param input The padded 64-byte block.
 * @param output Receives the 20-byte digest.
 */
void sha1SingleBlock(const unsigned char input[64], unsigned char output[20]) {
    DWORD a = 0x67452301, b = 0xEFCDAB89, c = 0x98BADCFE, d = 0x10325476, e = 0xC3D2E1F0;
    DWORD w[80];
    size_t i;
    for (i = 0; i < 16; i++) {
        w[i] = umskt::loadBE32(input + 4 * i);
    }
    for (i = 16; i < 80; i++) {
        w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    }
    for (i = 0; i < 80; i++) {
        DWORD fn, k;
        if (i < 20) {
            fn = (b & c) | (~b & d);
            k = 0x5A827999;
        } else if (i < 40) {
            fn = b ^ c ^ d;
            k = 0x6ED9EBA1;
        } else if (i < 60) {
            fn = (b & c) | (b & d) | (c & d);
            k = 0x8F1BBCDC;
        } else {
            fn = b ^ c ^ d;
            k = 0xCA62C1D6;
        }
        DWORD tmp = rol(a, 5) + fn + e + w[i] + k;
        e = d;
        d = c;
        c = rol(b, 30);
        b = a;
        a = tmp;
    }
    umskt::storeBE32(output, a + 0x67452301);
    umskt::storeBE32(output + 4, b + 0xEFCDAB89);
    umskt::storeBE32(output + 8, c + 0x98BADCFE);
    umskt::storeBE32(output + 12, d + 0x10325476);
    umskt::storeBE32(output + 16, e + 0xC3D2E1F0);
}

/**
 * Calculate the round function of the Feistel network: SHA-1 of one half and the key.
 *
 * @param half The half of the buffer that goes into the hash.
 * @param halfSize The size of the half in bytes.
 * @param key The key bytes.
 * @param keySize The size of the key in bytes.
 * @param prefix true to put the byte 0x79 before the message.
 * @param out Receives halfSize bytes of the digest. For an odd byte count the
 *            last bytes come from the next digest word.
 */
void feistelRound(const unsigned char *half, size_t halfSize, const unsigned char *key, size_t keySize, bool prefix,
                  unsigned char out[20]) {
    unsigned char input[64];
    memset(input, 0, sizeof(input));
    size_t n = 0;
    if (prefix) {
        input[n++] = 0x79;
    }
    memcpy(input + n, half, halfSize);
    n += halfSize;
    memcpy(input + n, key, keySize);
    n += keySize;
    input[n] = 0x80;
    input[sizeof(input) - 1] = (unsigned char)(n * 8);
    input[sizeof(input) - 2] = (unsigned char)(n * 8 / 0x100);
    sha1SingleBlock(input, out);
    for (size_t i = halfSize & ~(size_t)3; i < halfSize; i++) {
        out[i] = out[i + 4 - (halfSize & 3)];
    }
}

/**
 * Encrypt a buffer with the 4-round Feistel network of the activation protocol.
 *
 * @param buffer The data. It is changed in place.
 * @param bufSize The size of the data in bytes.
 * @param key The key bytes.
 * @param keySize The size of the key in bytes.
 * @param prefix true for the modes that put 0x79 before the SHA-1 message.
 */
void mix(unsigned char *buffer, size_t bufSize, const unsigned char *key, size_t keySize, bool prefix) {
    unsigned char digest[20];
    size_t half = bufSize / 2;
    for (int round = 0; round < 4; round++) {
        feistelRound(buffer + half, half, key, keySize, prefix, digest);
        for (size_t i = 0; i < half; i++) {
            unsigned char tmp = buffer[i + half];
            buffer[i + half] = buffer[i] ^ digest[i];
            buffer[i] = tmp;
        }
    }
}

/**
 * Decrypt a buffer that mix encrypted. This is the opposite of mix.
 *
 * @param buffer The data. It is changed in place.
 * @param bufSize The size of the data in bytes.
 * @param key The key bytes.
 * @param keySize The size of the key in bytes.
 * @param prefix true for the modes that put 0x79 before the SHA-1 message.
 */
void unmix(unsigned char *buffer, size_t bufSize, const unsigned char *key, size_t keySize, bool prefix) {
    unsigned char digest[20];
    size_t half = bufSize / 2;
    for (int round = 0; round < 4; round++) {
        feistelRound(buffer, half, key, keySize, prefix, digest);
        for (size_t i = 0; i < half; i++) {
            unsigned char tmp = buffer[i];
            buffer[i] = buffer[i + half] ^ digest[i];
            buffer[i + half] = tmp;
        }
    }
}

/**
 * Get the hardware ID and the version from a decoded installation ID (new format).
 *
 * @param iid The decoded installation ID bytes.
 * @param hwid Receives the 8-byte hardware ID.
 * @param version Receives the version number (3 bits).
 */
void decodeIidNewVersion(const unsigned char *iid, unsigned char *hwid, int *version) {
    DWORD buffer[5];
    for (int i = 0; i < 5; i++) {
        buffer[i] = umskt::loadLE32(iid + (4 * i));
    }
    DWORD v1 = (buffer[3] & 0xFFFFFFF8) | 2;
    DWORD v2 = ((buffer[3] & 7) << 29) | (buffer[2] >> 3);
    QWORD hardwareIDVal = ((QWORD)v1 << 32) | v2;
    umskt::storeLE64(hwid, hardwareIDVal);
    *version = buffer[0] & 7;
}

/**
 * Read a decimal number from a part of a string.
 *
 * The function stops at the first character that is not a digit.
 *
 * @param text The string. NULL gives 0.
 * @param offset The index of the first digit.
 * @param count The maximum number of digits.
 * @return The value, or 0 if the string is shorter than offset.
 */
DWORD decAt(const char *text, int offset, int count) {
    DWORD value = 0;
    if (!text) {
        return 0;
    }
    for (int index = 0; index < offset; index++) {
        if (!text[index]) {
            return 0;
        }
    }
    for (int index = 0; index < count; index++) {
        char ch = text[offset + index];
        if (ch < '0' || ch > '9') {
            break;
        }
        value = value * 10 + (DWORD)(ch - '0');
    }
    return value;
}

/**
 * Copy a part of a string and change lowercase letters to uppercase.
 *
 * @param dst Receives up to count characters and a NUL. It must have count + 1 bytes.
 * @param text The source string. NULL gives an empty string.
 * @param offset The index of the first character.
 * @param count The maximum number of characters.
 */
void takeUpper(char *dst, const char *text, int offset, int count) {
    int index = 0;
    int seen = 0;
    if (text) {
        while (text[seen] && seen < offset) {
            seen++;
        }
        if (seen == offset) {
            for (; index < count && text[offset + index]; index++) {
                char ch = text[offset + index];
                if (ch >= 'a' && ch <= 'z') {
                    ch = (char)(ch - 32);
                }
                dst[index] = ch;
            }
        }
    }
    dst[index] = 0;
}

/**
 * Parse the digits of an installation ID into a little-endian byte number.
 *
 * Each group of 5 or 6 digits ends with a check digit (sum mod 7, with every
 * second digit doubled).
 *
 * @param text The installation ID. Spaces and hyphens are ignored.
 * @param out Receives 20 bytes, least significant first, filled with zeros.
 * @param totalCount Receives the number of data digits (41, or 45 and more).
 * @return SUCCESS, or one of the ERR_* values.
 */
int parseInstallationId(const char *text, unsigned char out[20], size_t *totalCount) {
    size_t len = 0, count = 0, total = 0;
    unsigned check = 0;
    for (const char *p = text; *p; p++) {
        if (*p == ' ' || *p == '-') {
            continue;
        }
        int d = *p - '0';
        if (d < 0 || d > 9) {
            return ERR_INVALID_CHARACTER;
        }
        if (count == 5 || p[1] == 0) {
            if (!count) {
                return (total == 45) ? ERR_TOO_LARGE : ERR_TOO_SHORT;
            }
            if (d != (int)(check % 7)) {
                return (count < 5) ? ERR_TOO_SHORT : ERR_INVALID_CHECK_DIGIT;
            }
            check = 0;
            count = 0;
            continue;
        }
        check += (count % 2 ? d * 2 : d);
        count++;
        total++;
        if (total > 50) {
            return ERR_TOO_LARGE;
        }
        unsigned char carry = (unsigned char)d;
        for (size_t i = 0; i < len; i++) {
            unsigned x = out[i] * 10 + carry;
            out[i] = x & 0xFF;
            carry = (unsigned char)(x >> 8);
        }
        if (carry) {
            assert(len < 20);
            out[len++] = carry;
        }
    }
    if (total != 41 && total < 45) {
        return ERR_TOO_SHORT;
    }
    for (; len < 20; len++) {
        out[len] = 0;
    }
    *totalCount = total;
    return SUCCESS;
}

/**
 * Encode a divisor as the 128-bit number of the confirmation ID.
 *
 * @param F The field.
 * @param d The divisor (after multiplication by the secret).
 * @param lo Receives the low 64 bits.
 * @param hi Receives the high 64 bits.
 */
void encodeDivisor(const Field &F, const Divisor &d, QWORD &lo, QWORD &hi) {
    const QWORD MOD = F.mod();
    if (d.u[0] == BAD) {
        // we can not get the zero divisor, actually...
        lo = mul128(MOD + 2, MOD, &hi);
    } else if (d.u[1] == BAD) {
        // O(1/MOD) chance
        lo = mul128(MOD + 1, d.u[0], &hi);
        lo += MOD;
        hi += (lo < MOD);
    } else {
        QWORD x1 = (d.u[1] % 2 ? d.u[1] + MOD : d.u[1]) / 2;
        QWORD x2sqr = F.sub(F.mul(x1, x1), d.u[0]);
        QWORD x2 = F.sqrt(x2sqr);
        if (x2 == BAD) {
            x2 = F.sqrt(F.mul(x2sqr, F.inv(F.params().nonResidue)));
            assert(x2 != BAD);
            lo = mul128(MOD + 1, MOD + x2, &hi);
            lo += x1;
            hi += (lo < x1);
        } else {
            // points (-x1+x2, v(-x1+x2)) and (-x1-x2, v(-x1-x2))
            QWORD x1a = F.sub(x1, x2);
            QWORD y1 = F.sub(d.v[0], F.mul(d.v[1], x1a));
            QWORD x2a = F.add(x1, x2);
            QWORD y2 = F.sub(d.v[0], F.mul(d.v[1], x2a));
            if (x1a > x2a) {
                QWORD tmp = x1a;
                x1a = x2a;
                x2a = tmp;
            }
            if ((y1 ^ y2) & 1) {
                QWORD tmp = x1a;
                x1a = x2a;
                x2a = tmp;
            }
            lo = mul128(MOD + 1, x1a, &hi);
            lo += x2a;
            hi += (lo < x2a);
        }
    }
}

/**
 * Write a 128-bit number as 35 decimal digits in 7 groups, each with a check digit.
 *
 * @param lo The low 64 bits.
 * @param hi The high 64 bits.
 * @param out Receives 48 characters and a NUL.
 */
void formatConfirmationId(QWORD lo, QWORD hi, char out[49]) {
    uint32_t encoded[4] = {(uint32_t)lo, (uint32_t)(lo >> 32), (uint32_t)hi, (uint32_t)(hi >> 32)};
    unsigned char decimal[35];
    for (int i = 0; i < 35; i++) {
        // Long division of the 128-bit number by 10, 32 bits at a time.
        QWORD rem = 0;
        for (int w = 3; w >= 0; w--) {
            QWORD cur = rem << 32 | encoded[w];
            encoded[w] = (uint32_t)(cur / 10);
            rem = cur % 10;
        }
        decimal[34 - i] = (unsigned char)rem;
    }
    assert(encoded[0] == 0 && encoded[1] == 0 && encoded[2] == 0 && encoded[3] == 0);
    char *q = out;
    for (int i = 0; i < 7; i++) {
        if (i) {
            *q++ = '-';
        }
        const unsigned char *p = decimal + i * 5;
        q[0] = p[0] + '0';
        q[1] = p[1] + '0';
        q[2] = p[2] + '0';
        q[3] = p[3] + '0';
        q[4] = p[4] + '0';
        q[5] = ((p[0] + p[1] * 2 + p[2] + p[3] * 2 + p[4]) % 7) + '0';
        q += 6;
    }
    *q = 0;
}

} // namespace

/**
 * Find if an integer is a valid ConfidMode value.
 */
bool ConfirmationID::isValidMode(int mode) {
    return mode >= (int)ConfidMode::Windows && mode <= (int)ConfidMode::OfficeAcc;
}

/**
 * Get the name of the "Activation" entry of keys.json that has the constants of a mode.
 */
const char *ConfirmationID::activationName(ConfidMode mode) {
    switch (mode) {
    case ConfidMode::Windows:
        return "Windows XP";
    case ConfidMode::OfficeXP:
    case ConfidMode::Office2K3:
    case ConfidMode::Office2K7:
        return "Office XP / Office 2003";
    case ConfidMode::PlusDME:
    case ConfidMode::OfficeAcc:
        break;
    }
    return "Windows XP Plus! Digital Media Edition";
}

/**
 * Calculate the confirmation ID for an installation ID.
 */
int ConfirmationID::Generate(const ConfidParams &params, const char *installation_id_str,
                             char confirmation_id[49], ConfidMode mode, const char *productid,
                             bool overrideVersion) {
    const Field F(params);
    const Jacobian J(F);
    const bool prefix = mixHasPrefix(mode);

    unsigned char installation_id[20]; // 10**45 < 256**19
    size_t totalCount = 0;
    int rc = parseInstallationId(installation_id_str, installation_id, &totalCount);
    if (rc != SUCCESS) {
        return rc;
    }
    unmix(installation_id, totalCount == 41 ? 17 : 19, params.iidKey, 4, prefix);
    if (mode != ConfidMode::OfficeAcc && installation_id[18] >= 0x10 && overrideVersion == false) {
        return ERR_UNKNOWN_VERSION;
    }
    if (mode == ConfidMode::OfficeAcc && installation_id[19] != 0xB) {
        return ERR_UNKNOWN_VERSION;
    }

    // Fields of the decoded installation ID, little-endian: bytes 0-7 hardware
    // ID, 8-15 product ID (low), 16 product ID (high), 17-18 key SHA-1 bits.
    QWORD hardwareId = umskt::loadLE64(installation_id);
    QWORD productIdLow = umskt::loadLE64(installation_id + 8);
    DWORD productIdHigh = installation_id[16];
    DWORD keySha1 = umskt::loadLE16(installation_id + 17);
    DWORD productID[4] = {0, 0, 0, 0};
    int version;

    switch (mode) {
    case ConfidMode::Windows:
    case ConfidMode::OfficeXP:
    case ConfidMode::PlusDME:
        productID[0] = productIdLow & ((1ul << 17) - 1);
        productID[1] = (productIdLow >> 17) & ((1ul << 10) - 1);
        productID[2] = (productIdLow >> 27) & ((1ul << 24) - 1);
        version = (productIdLow >> 51) & 15;
        productID[3] = (DWORD)((productIdLow >> 55) | ((QWORD)productIdHigh << 9));
        if (!overrideVersion) {
            if (mode == ConfidMode::Windows && version != (totalCount == 41 ? 9 : 10)) {
                return ERR_UNKNOWN_VERSION;
            }
            if (mode == ConfidMode::OfficeXP && version != 1) {
                return ERR_UNKNOWN_VERSION;
            }
        }
        break;
    case ConfidMode::OfficeAcc:
        productID[0] = productIdLow & ((1ul << 17) - 1);
        productID[1] = (productIdLow >> 17) & ((1ul << 10) - 1);
        productID[2] = (keySha1 << 8) | productIdHigh;
        productID[3] = (productIdLow >> 27) & ((1ul << 17) - 1);
        break;
    case ConfidMode::Office2K3:
    case ConfidMode::Office2K7: {
        unsigned char hardwareID[8];
        decodeIidNewVersion(installation_id, hardwareID, &version);
        if (!overrideVersion) {
            if (mode == ConfidMode::Office2K3 && version != 3) {
                return ERR_UNKNOWN_VERSION;
            }
            if (mode == ConfidMode::Office2K7 && version != 4) {
                return ERR_UNKNOWN_VERSION;
            }
        }
        hardwareId = umskt::loadLE64(hardwareID);
        char channelid[8];
        productID[0] = decAt(productid, 0, 5);
        takeUpper(channelid, productid, 6, 3);
        if (strcmp(channelid, "OEM") == 0) {
            productID[1] = decAt(productid, 12, 3);
            productID[2] = (decAt(productid, 15, 1) * 100000) + decAt(productid, 18, 5);
            productID[2] = calculateCheckDigit(productID[2]);
            productID[3] = (decAt(productid, 10, 2) * 1000) + productID[3];
        } else {
            productID[1] = decAt(productid, 6, 3);
            productID[2] = decAt(productid, 10, 7);
            productID[3] = decAt(productid, 18, 5);
        }
        break;
    }
    }

    unsigned char keybuf[16];
    umskt::storeLE64(keybuf, hardwareId);
    QWORD productIdMixed = (QWORD)productID[0] << 41 | (QWORD)productID[1] << 58 | (QWORD)productID[2] << 17 | productID[3];
    umskt::storeLE64(keybuf + 8, productIdMixed);

    // Find a divisor from the mixed hardware and product ID. 14 bytes are
    // mixed; the attempt counter changes them until u has a v.
    Divisor d = Divisor::zero();
    unsigned attempt;
    for (attempt = 0; attempt <= 0x80; attempt++) {
        unsigned char buffer[16];
        memset(buffer, 0, sizeof(buffer));
        if (mode == ConfidMode::Office2K3 || mode == ConfidMode::Office2K7) {
            buffer[6] = (unsigned char)attempt;
        } else {
            buffer[7] = (unsigned char)attempt;
        }
        mix(buffer, 14, keybuf, 16, prefix);
        QWORD lo = umskt::loadLE64(buffer);
        QWORD hi = umskt::loadLE64(buffer + 8);
        QWORD x2 = F.quotient(lo, hi);
        QWORD x1 = lo - x2 * F.mod();
        x2++;
        d.u[0] = F.sub(F.mul(x1, x1), F.mul(params.nonResidue, F.mul(x2, x2)));
        d.u[1] = F.add(x1, x1);
        if (J.findV(d)) {
            break;
        }
    }
    if (attempt > 0x80) {
        return ERR_UNLUCKY;
    }
    d = J.mul(d, params.mulLo, params.mulHi);

    QWORD encodedLo, encodedHi;
    encodeDivisor(F, d, encodedLo, encodedHi);
    formatConfirmationId(encodedLo, encodedHi, confirmation_id);
    return SUCCESS;
}
