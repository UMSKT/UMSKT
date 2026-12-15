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

#ifndef UMSKT_CONFID_H
#define UMSKT_CONFID_H

#include "../libumskt.h"

// Confirmation ID generator constants
#define SUCCESS 0
#define ERR_TOO_SHORT 1
#define ERR_TOO_LARGE 2
#define ERR_INVALID_CHARACTER 3
#define ERR_INVALID_CHECK_DIGIT 4
#define ERR_UNKNOWN_VERSION 5
#define ERR_UNLUCKY 6


typedef struct {
    QWORD u[2];
    QWORD v[2];
} TDivisor;

class ConfirmationID {
    /**
     * Add the mod-7 check digit to a product ID segment.
     *
     * @param pid The 6-digit segment.
     * @return The 7-digit value: pid * 10 + check digit.
     */
    static int calculateCheckDigit(int pid);
    /** Add in the field GF(MOD): (x + y) mod MOD. x and y must be less than MOD. */
    static QWORD residue_add(QWORD x, QWORD y);
    /** Subtract in the field GF(MOD): (x - y) mod MOD. x and y must be less than MOD. */
    static QWORD residue_sub(QWORD x, QWORD y);
    /**
     * Multiply two 64-bit numbers and get the 128-bit product.
     *
     * Each processor family has its own version of this function.
     *
     * @param a The first factor.
     * @param b The second factor.
     * @param hi Receives the upper 64 bits of the product.
     * @return The lower 64 bits of the product.
     */
    static QWORD __umul128(QWORD a, QWORD b, QWORD* hi);
    /**
     * Calculate floor((hi:lo) / MOD) without a division instruction.
     *
     * The function multiplies by a precalculated reciprocal of MOD for the current
     * activation mode.
     *
     * @param lo The lower 64 bits of the dividend.
     * @param hi The upper 64 bits of the dividend.
     * @return The quotient.
     */
    static QWORD ui128_quotient_mod(QWORD lo, QWORD hi);
    /** Multiply in the field GF(MOD): (x * y) mod MOD. x and y must be less than MOD. */
    static QWORD residue_mul(QWORD x, QWORD y);
    /** Calculate a power in the field GF(MOD): x^y mod MOD. */
    static QWORD residue_pow(QWORD x, QWORD y);
    /**
     * Find the inverse of u modulo v with the extended Euclidean algorithm.
     *
     * @param u The number to invert. It must not be 0.
     * @param v The modulus.
     * @return The value u^-1 mod v.
     */
    static QWORD inverse(QWORD u, QWORD v);
    /** Find the inverse in the field GF(MOD): x^-1 mod MOD. x must not be 0. */
    static QWORD residue_inv(QWORD x);
    /**
     * Find a square root in the field GF(MOD) with the Tonelli-Shanks algorithm.
     *
     * @param what The number.
     * @return A value x with x * x = what, 0 if what is 0, or BAD (all bits set)
     *         if what is not a square.
     */
    static QWORD residue_sqrt(QWORD what);
    /**
     * Calculate the v polynomial of a divisor from its u polynomial.
     *
     * The function finds v = v0 + v1 * x so that u divides v^2 - f.
     *
     * @param d The divisor. u must be set. The function writes v.
     * @return 1 on success, 0 if no v exists.
     */
    static int find_divisor_v(TDivisor* d);
    /**
     * Multiply two polynomials over GF(MOD) and add the product to result.
     *
     * @param adeg The degree of a, or -1 for the zero polynomial.
     * @param a The coefficients of a, lowest degree first.
     * @param bdeg The degree of b, or -1 for the zero polynomial.
     * @param b The coefficients of b, lowest degree first.
     * @param resultprevdeg The current degree of result.
     * @param result The accumulator. It receives result + a * b.
     * @return The new degree of result, or -1 if it is the zero polynomial.
     */
    static int polynomial_mul(int adeg, const QWORD a[], int bdeg, const QWORD b[], int resultprevdeg, QWORD result[]);
    /**
     * Divide a polynomial by a monic polynomial over GF(MOD).
     *
     * @param adeg The degree of a.
     * @param a The dividend. It receives the remainder.
     * @param bdeg The degree of b. It must be 0 or more.
     * @param b The divisor. Its top coefficient must be 1.
     * @param quotient Receives the quotient. NULL is permitted.
     * @return The degree of the remainder, or -1 if it is 0.
     */
    static int polynomial_div_monic(int adeg, QWORD a[], int bdeg, const QWORD b[], QWORD* quotient);
    /**
     * Extended Euclidean algorithm for polynomials of degree 2 or less over GF(MOD).
     *
     * The function finds gcd = mult1 * a + mult2 * b.
     *
     * @param adeg The degree of a.
     * @param a The first polynomial.
     * @param bdeg The degree of b.
     * @param b The second polynomial.
     * @param pgcddeg Receives the degree of gcd.
     * @param gcd Receives the greatest common divisor.
     * @param pmult1deg Receives the degree of mult1.
     * @param mult1 Receives the factor for a.
     * @param pmult2deg Receives the degree of mult2.
     * @param mult2 Receives the factor for b.
     */
    static void polynomial_xgcd(int adeg, const QWORD a[3], int bdeg, const QWORD b[3], int* pgcddeg, QWORD gcd[3], int* pmult1deg, QWORD mult1[3], int* pmult2deg, QWORD mult2[3]);
    /**
     * Convert a divisor to the polynomials u and v.
     *
     * A divisor with u[1] = BAD has degree 1. A divisor with u[0] = BAD is the zero divisor.
     *
     * @param src The divisor.
     * @param polyu Receives u, a monic polynomial.
     * @param polyv Receives v.
     * @return The degree of u: 2, 1 or 0.
     */
    static int u2poly(const TDivisor* src, QWORD polyu[3], QWORD polyv[2]);
    /**
     * Add two divisors on the Jacobian of the hyperelliptic curve (Cantor's algorithm).
     *
     * @param src1 The first divisor.
     * @param src2 The second divisor.
     * @param dst Receives the reduced sum. dst can be src1 or src2.
     */
    static void divisor_add(const TDivisor* src1, const TDivisor* src2, TDivisor* dst);
    /**
     * Multiply a divisor by a 64-bit scalar with double-and-add.
     *
     * @param src The divisor.
     * @param mult The scalar. 0 gives the zero divisor.
     * @param dst Receives the product.
     */
    static void divisor_mul(const TDivisor* src, QWORD mult, TDivisor* dst);
    /**
     * Multiply a divisor by a 128-bit scalar with double-and-add.
     *
     * @param src The divisor.
     * @param mult_lo The lower 64 bits of the scalar.
     * @param mult_hi The upper 64 bits of the scalar.
     * @param dst Receives the product.
     */
    static void divisor_mul128(const TDivisor* src, QWORD mult_lo, QWORD mult_hi, TDivisor* dst);
    /**
     * Rotate a 32-bit value to the left.
     *
     * @param x The value.
     * @param shift The number of bits, 1 to 31.
     * @return The rotated value.
     */
    static unsigned rol(unsigned x, int shift);
    /**
     * Calculate SHA-1 of one 64-byte block that already has its padding.
     *
     * @param input The padded 64-byte block.
     * @param output Receives the 20-byte digest.
     */
    static void sha1_single_block(unsigned char input[64], unsigned char output[20]);
    /**
     * Get the hardware ID and the version from a decoded installation ID (new format).
     *
     * @param iid The decoded installation ID bytes.
     * @param hwid Receives the 8-byte hardware ID.
     * @param version Receives the version number (3 bits).
     */
    static void decode_iid_new_version(unsigned char* iid, unsigned char* hwid, int* version);
    /**
     * Encrypt a buffer with the 4-round Feistel network of the activation protocol.
     *
     * The round function is SHA-1 of one half of the buffer and the key.
     * The current activation mode selects the message format.
     *
     * @param buffer The data. It is changed in place.
     * @param bufSize The size of the data in bytes.
     * @param key The key bytes.
     * @param keySize The size of the key in bytes.
     */
    static void Mix(unsigned char* buffer, size_t bufSize, const unsigned char* key, size_t keySize);
    /**
     * Decrypt a buffer that Mix encrypted. This is the opposite of Mix.
     *
     * @param buffer The data. It is changed in place.
     * @param bufSize The size of the data in bytes.
     * @param key The key bytes.
     * @param keySize The size of the key in bytes.
     */
    static void Unmix(unsigned char* buffer, size_t bufSize, const unsigned char* key, size_t keySize);

public:
    /**
     * Calculate the confirmation ID for an installation ID.
     *
     * @param installation_id_str The installation ID. Spaces and hyphens are ignored.
     * @param confirmation_id Receives the confirmation ID text (48 characters and a NUL).
     * @param mode The activation mode, one of UMSKT_CONFID_MODE_*.
     * @param productid The product ID. Office 2003 and Office 2007 need it. Else NULL.
     * @param overrideVersion true to accept an installation ID with an unknown version.
     * @return SUCCESS (0), or one of the ERR_* values.
     */
    static int Generate(const char* installation_id_str, char confirmation_id[49], int mode, const char *productid, bool overrideVersion);
};

#endif //UMSKT_CONFID_H
