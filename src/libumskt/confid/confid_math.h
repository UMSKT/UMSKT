/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * The arithmetic of the confirmation ID: the prime field GF(p), polynomials
 * over it, and divisors on the Jacobian of the hyperelliptic curve
 * y^2 = f(x), with f of degree 5. The algorithm is from diamondggg (2017/2018).
 *
 * There is no global state. A ConfidParams constant holds the numbers of one
 * product family, and each object refers to it. So two calls can run at the
 * same time with different families.
 */

#ifndef UMSKT_CONFID_MATH_H
#define UMSKT_CONFID_MATH_H

#include "../libumskt.h"
#include "../../crypto/wide_mul.h"

namespace umskt::confid {

/** The value of an absent coefficient or of the zero divisor ("bad"). */
inline constexpr u64 BAD = 0xFFFFFFFFFFFFFFFFull;

/**
 * The constants of one product family.
 *
 * The three families are Windows XP and Server 2003; Office XP, 2003 and
 * 2007; Plus! Digital Media Edition and Office Access.
 */
struct ConfidParams {
    u64 mod;          /**< The prime p of the field. It is less than 2^57. */
    u64 nonResidue;   /**< A value that is not a square mod p (Tonelli-Shanks). */
    u64 f[6];         /**< The curve polynomial f, lowest degree first. f[5] is 1. */
    u64 recipLo;      /**< Low 64 bits of ceil(2^170 / p). */
    u64 recipHi;      /**< High bits of ceil(2^170 / p). */
    u64 mulLo;        /**< Low 64 bits of the secret divisor multiplier. */
    u64 mulHi;        /**< High 64 bits of the secret divisor multiplier. */
    u8 iidKey[4];     /**< The key that Unmix uses on the installation ID. */

    /**
     * Make the constants of a product family from the decimal strings of
     * an "Activation" entry of keys.json. The function calculates the
     * reciprocal of p and the non-residue.
     *
     * @param p The prime p of the field ("p"). It must be odd, more than
     *          2^42 and less than 2^57.
     * @param f The six coefficients of the curve polynomial ("x" "0" to "5"),
     *          lowest degree first. Each must be less than p, and f[5] must be 1.
     * @param priv The secret divisor multiplier, less than 2^128 ("priv").
     * @param iidKey The key of the installation ID, less than 2^32 ("iid_key").
     * @param out Receives the constants.
     * @return false if a value is missing, is not a decimal number or is out of range.
     */
    static bool fromDecimal(const char *p, const char *const f[6], const char *priv, const char *iidKey,
                            ConfidParams &out);
};

// The 64 x 64 = 128 bit multiplication is shared with the BN kernels.
using umskt::mul128;

/**
 * The prime field GF(p) of one product family.
 *
 * All values must be less than p. The functions cannot fail.
 */
class Field {
public:
    /**
     * Make the field of a product family.
     *
     * @param params The constants. They must stay valid while the field is used.
     */
    explicit Field(const ConfidParams &params) : p_(params) {}

    /** Get the constants of the field. */
    const ConfidParams &params() const { return p_; }

    /** Get the prime p. */
    u64 mod() const { return p_.mod; }

    /** Calculate (x + y) mod p. */
    u64 add(u64 x, u64 y) const;

    /** Calculate (x - y) mod p. */
    u64 sub(u64 x, u64 y) const;

    /** Calculate (x * y) mod p. */
    u64 mul(u64 x, u64 y) const;

    /** Calculate x^y mod p. */
    u64 pow(u64 x, u64 y) const;

    /** Calculate x^-1 mod p. x must not be 0. */
    u64 inv(u64 x) const;

    /** Calculate x^-1 mod p with shifts and subtractions only. inv() uses it on 16-bit processors. */
    u64 invBinary(u64 x) const;

    /**
     * Find a square root mod p with the Tonelli-Shanks algorithm.
     *
     * @param what The number.
     * @return A value x with x * x = what, 0 if what is 0, or BAD if what is not a square.
     */
    u64 sqrt(u64 what) const;

    /**
     * Calculate floor((hi:lo) / p) with the precalculated reciprocal of p.
     *
     * @param lo The lower 64 bits of the dividend.
     * @param hi The upper 64 bits of the dividend.
     * @return The quotient.
     */
    u64 quotient(u64 lo, u64 hi) const;

private:
    const ConfidParams &p_;
};

/**
 * One element of a field, with arithmetic operators.
 *
 * A Residue is a value and a reference to its field. Both operands of an
 * operator must belong to the same field.
 */
class Residue {
public:
    /**
     * Make an element.
     *
     * @param field The field.
     * @param value The value. It must be less than p.
     */
    Residue(const Field &field, u64 value) : f_(&field), v_(value) {}

    /** Get the value. */
    u64 value() const { return v_; }

    /** Add two elements. */
    Residue operator+(Residue o) const { return Residue(*f_, f_->add(v_, o.v_)); }

    /** Subtract two elements. */
    Residue operator-(Residue o) const { return Residue(*f_, f_->sub(v_, o.v_)); }

    /** Negate an element. */
    Residue operator-() const { return Residue(*f_, f_->sub(0, v_)); }

    /** Multiply two elements. */
    Residue operator*(Residue o) const { return Residue(*f_, f_->mul(v_, o.v_)); }

    /** Compare two elements. */
    bool operator==(const Residue &o) const { return v_ == o.v_; }

    /** Get the inverse. The value must not be 0. */
    Residue inverse() const { return Residue(*f_, f_->inv(v_)); }

    /** Raise to a power. */
    Residue pow(u64 e) const { return Residue(*f_, f_->pow(v_, e)); }

    /**
     * Find a square root.
     *
     * @param out Receives the root.
     * @return true if the element is a square, false if it is not.
     */
    bool sqrt(Residue &out) const {
        u64 r = f_->sqrt(v_);
        if (r == BAD) {
            return false;
        }
        out = Residue(*f_, r);
        return true;
    }

private:
    const Field *f_;
    u64 v_;
};

/**
 * Polynomials over a field, as coefficient arrays with a degree.
 *
 * A degree of -1 is the zero polynomial. Coefficients are lowest degree first.
 */
class Polynomials {
public:
    /** Make the polynomial functions of a field. */
    explicit Polynomials(const Field &field) : F(field) {}

    /**
     * Multiply two polynomials and add the product to result.
     *
     * @param adeg The degree of a.
     * @param a The coefficients of a.
     * @param bdeg The degree of b.
     * @param b The coefficients of b.
     * @param resultprevdeg The current degree of result.
     * @param result The accumulator. It receives result + a * b.
     * @return The new degree of result.
     */
    int mul(int adeg, const u64 a[], int bdeg, const u64 b[], int resultprevdeg, u64 result[]) const;

    /**
     * Divide a polynomial by a monic polynomial.
     *
     * @param adeg The degree of a.
     * @param a The dividend. It receives the remainder.
     * @param bdeg The degree of b. It must be 0 or more.
     * @param b The divisor. Its top coefficient must be 1.
     * @param quotient Receives the quotient. NULL is permitted.
     * @return The degree of the remainder.
     */
    int divMonic(int adeg, u64 a[], int bdeg, const u64 b[], u64 *quotient) const;

    /**
     * Extended Euclidean algorithm for polynomials of degree 2 or less:
     * gcd = mult1 * a + mult2 * b.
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
    void xgcd(int adeg, const u64 a[3], int bdeg, const u64 b[3], int *pgcddeg, u64 gcd[3],
              int *pmult1deg, u64 mult1[3], int *pmult2deg, u64 mult2[3]) const;

private:
    const Field &F;
};

/**
 * A reduced divisor in Mumford form: u = x^2 + u[1] x + u[0], v = v[1] x + v[0].
 *
 * u[1] = BAD means degree 1 (u = x + u[0]). u[0] = BAD means the zero divisor.
 */
struct Divisor {
    u64 u[2]; /**< The u coefficients. */
    u64 v[2]; /**< The v coefficients. */

    /** Make the zero divisor. */
    static Divisor zero() { return Divisor{{BAD, BAD}, {BAD, BAD}}; }

    /** Find if this is the zero divisor. */
    bool isZero() const { return u[0] == BAD; }
};

/**
 * The divisor group (Jacobian) of the curve y^2 = f(x) of one product family.
 */
class Jacobian {
public:
    /** Make the group of a field. The curve polynomial comes from the field's constants. */
    explicit Jacobian(const Field &field) : F(field), P(field) {}

    /**
     * Calculate v from u, so that u divides v^2 - f.
     *
     * @param d The divisor. u must be set. The function writes v.
     * @return true on success, false if no v exists.
     */
    bool findV(Divisor &d) const;

    /**
     * Add two divisors (Cantor's algorithm).
     *
     * @param a The first divisor.
     * @param b The second divisor.
     * @return The reduced sum.
     */
    Divisor add(const Divisor &a, const Divisor &b) const;

    /**
     * Multiply a divisor by a 128-bit scalar with double-and-add.
     *
     * @param d The divisor.
     * @param lo The lower 64 bits of the scalar.
     * @param hi The upper 64 bits of the scalar.
     * @return The product. A scalar of 0 gives the zero divisor.
     */
    Divisor mul(const Divisor &d, u64 lo, u64 hi) const;

private:
    /**
     * Convert a divisor to the polynomials u and v.
     *
     * @return The degree of u: 2, 1 or 0.
     */
    static int toPoly(const Divisor &src, u64 polyu[3], u64 polyv[2]);

    const Field &F;
    Polynomials P;
};

} // namespace umskt::confid

#endif // UMSKT_CONFID_MATH_H
