/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#ifndef UMSKT_MINI_OPENSSL_H
#define UMSKT_MINI_OPENSSL_H

#include <stddef.h>
#include "../stdint_short.h"

/* Values of the top and bottom arguments of BN_rand(). */
#define BN_RAND_TOP_ANY    (-1)
#define BN_RAND_TOP_ONE    0
#define BN_RAND_TOP_TWO    1
#define BN_RAND_BOTTOM_ANY 0
#define BN_RAND_BOTTOM_ODD 1

#define SHA_DIGEST_LENGTH 20

/** One digit (limb) of a BIGNUM. */
typedef u32 BN_ULONG;

struct bignum_st;
struct bn_ctx_st;
struct ec_group_st;
struct ec_point_st;

typedef struct bignum_st BIGNUM;
typedef struct bn_ctx_st BN_CTX;
typedef struct ec_group_st EC_GROUP;
typedef struct ec_point_st EC_POINT;


/**
 * Make a new BIGNUM with the value 0.
 *
 * @return The new BIGNUM, or NULL if there is no memory. Free it with BN_free().
 */
BIGNUM *BN_new(void);

/**
 * Make a copy of a BIGNUM.
 *
 * @param a The BIGNUM to copy.
 * @return The new copy, or NULL on error. Free it with BN_free().
 */
BIGNUM *BN_dup(const BIGNUM *a);

/**
 * Free a BIGNUM and its digits.
 *
 * @param a The BIGNUM, or NULL.
 */
void BN_free(BIGNUM *a);

/**
 * Set a BIGNUM to 0.
 *
 * @param a The BIGNUM.
 * @return 1.
 */
int BN_zero(BIGNUM *a);

/**
 * Set a BIGNUM to a 32-bit value.
 *
 * @param a The BIGNUM.
 * @param w The value.
 * @return 1 on success, 0 if there is no memory.
 */
int BN_set_word(BIGNUM *a, BN_ULONG w);

/**
 * Copy the value of a BIGNUM into another BIGNUM.
 *
 * @param to Receives the value.
 * @param from The value to copy.
 * @return 1 on success, 0 if there is no memory.
 */
int BN_copy(BIGNUM *to, const BIGNUM *from);

/**
 * Compare the absolute values of two BIGNUMs.
 *
 * @param a First value.
 * @param b Second value.
 * @return -1 if |a| < |b|, 0 if they are equal, 1 if |a| > |b|.
 */
int BN_ucmp(const BIGNUM *a, const BIGNUM *b);

/**
 * Tell if a BIGNUM is 0.
 *
 * @param a The BIGNUM.
 * @return 1 if the value is 0, else 0.
 */
int BN_is_zero(const BIGNUM *a);

/**
 * Tell if a BIGNUM is odd.
 *
 * @param a The BIGNUM.
 * @return 1 if the value is odd, else 0.
 */
int BN_is_odd(const BIGNUM *a);

/**
 * Get the number of significant bits of a BIGNUM.
 *
 * @param a The BIGNUM.
 * @return The position of the highest set bit plus 1, or 0 for the value 0.
 */
int BN_num_bits(const BIGNUM *a);

/**
 * Get the number of bytes that the value of a BIGNUM needs.
 *
 * @param a The BIGNUM.
 * @return (BN_num_bits(a) + 7) / 8.
 */
int BN_num_bytes(const BIGNUM *a);

/**
 * Set one bit of a BIGNUM to 1.
 *
 * @param a The BIGNUM.
 * @param n Bit number, 0 for the lowest bit.
 * @return 1 on success, 0 on error.
 */
int BN_set_bit(BIGNUM *a, int n);

/**
 * Tell if one bit of a BIGNUM is 1.
 *
 * @param a The BIGNUM.
 * @param n Bit number, 0 for the lowest bit.
 * @return 1 if the bit is 1, else 0.
 */
int BN_is_bit_set(const BIGNUM *a, int n);

/**
 * Keep only the lowest bits of a BIGNUM.
 *
 * @param a The BIGNUM.
 * @param n Number of bits to keep.
 * @return 1 on success, 0 if n is negative.
 */
int BN_mask_bits(BIGNUM *a, int n);

/**
 * Shift a BIGNUM to the left: r = a * 2^n.
 *
 * @param r Receives the result. It can be a.
 * @param a The value.
 * @param n Number of bits.
 * @return 1 on success, 0 on error.
 */
int BN_lshift(BIGNUM *r, const BIGNUM *a, int n);

/**
 * Shift a BIGNUM to the right by one bit: r = a / 2.
 *
 * @param r Receives the result. It can be a.
 * @param a The value.
 * @return 1 on success, 0 on error.
 */
int BN_rshift1(BIGNUM *r, const BIGNUM *a);

/**
 * Add two signed BIGNUMs: r = a + b.
 *
 * @param r Receives the result. It can be a or b.
 * @param a First value.
 * @param b Second value.
 * @return 1 on success, 0 on error.
 */
int BN_add(BIGNUM *r, const BIGNUM *a, const BIGNUM *b);

/**
 * Subtract two signed BIGNUMs: r = a - b.
 *
 * @param r Receives the result. It can be a or b.
 * @param a First value.
 * @param b Second value.
 * @return 1 on success, 0 on error.
 */
int BN_sub(BIGNUM *r, const BIGNUM *a, const BIGNUM *b);

/**
 * Multiply a BIGNUM by a 32-bit value: a = a * w.
 *
 * @param a The BIGNUM.
 * @param w The multiplier.
 * @return 1 on success, 0 on error.
 */
int BN_mul_word(BIGNUM *a, BN_ULONG w);

/**
 * Add a 32-bit value to a BIGNUM: a = a + w.
 *
 * @param a The BIGNUM.
 * @param w The value to add.
 * @return 1 on success, 0 on error.
 */
int BN_add_word(BIGNUM *a, BN_ULONG w);

/**
 * Subtract a 32-bit value from a BIGNUM: a = a - w.
 *
 * @param a The BIGNUM.
 * @param w The value to subtract.
 * @return 1 on success, 0 on error.
 */
int BN_sub_word(BIGNUM *a, BN_ULONG w);

/**
 * Divide a BIGNUM by a 32-bit value: a = a / w.
 *
 * @param a The BIGNUM. Receives the quotient.
 * @param w The divisor.
 * @return The remainder, or (BN_ULONG)-1 if w is 0.
 */
BN_ULONG BN_div_word(BIGNUM *a, BN_ULONG w);

/**
 * Read a decimal string into a BIGNUM.
 *
 * @param a The BIGNUM. If *a is NULL, the function makes a new BIGNUM.
 * @param str Decimal digits, with an optional "+" sign.
 * @return The number of digits read, or 0 on error.
 */
int BN_dec2bn(BIGNUM **a, const char *str);

/**
 * Write a BIGNUM as a decimal string.
 *
 * @param a The BIGNUM.
 * @return A new string, or NULL if there is no memory. Free it with free().
 */
char *BN_bn2dec(const BIGNUM *a);

/**
 * Write the absolute value of a BIGNUM as big-endian bytes.
 *
 * @param a The BIGNUM.
 * @param to Receives BN_num_bytes(a) bytes.
 * @return The number of bytes written.
 */
int BN_bn2bin(const BIGNUM *a, unsigned char *to);

/**
 * Read big-endian bytes into a BIGNUM.
 *
 * @param s The bytes.
 * @param len Number of bytes.
 * @param ret Receives the value. If NULL, the function makes a new BIGNUM.
 * @return The BIGNUM, or NULL on error.
 */
BIGNUM *BN_bin2bn(const unsigned char *s, int len, BIGNUM *ret);

/**
 * Read little-endian bytes into a BIGNUM.
 *
 * @param s The bytes.
 * @param len Number of bytes.
 * @param ret Receives the value. If NULL, the function makes a new BIGNUM.
 * @return The BIGNUM, or NULL on error.
 */
BIGNUM *BN_lebin2bn(const unsigned char *s, int len, BIGNUM *ret);

/**
 * Write the absolute value of a BIGNUM as little-endian bytes, with zero padding.
 *
 * @param a The BIGNUM.
 * @param to Receives tolen bytes.
 * @param tolen Number of bytes to write.
 * @return tolen, or -1 if the value does not fit.
 */
int BN_bn2lebinpad(const BIGNUM *a, unsigned char *to, int tolen);

/**
 * Add modulo m: r = (a + b) mod m.
 *
 * @param r Receives the result, 0 to m - 1.
 * @param a First value.
 * @param b Second value.
 * @param m The modulus.
 * @param ctx Not used. NULL is permitted.
 * @return 1 on success, 0 on error.
 */
int BN_mod_add(BIGNUM *r, const BIGNUM *a, const BIGNUM *b, const BIGNUM *m, BN_CTX *ctx);

/**
 * Subtract modulo m: r = (a - b) mod m.
 *
 * @param r Receives the result, 0 to m - 1.
 * @param a First value.
 * @param b Second value.
 * @param m The modulus.
 * @param ctx Not used. NULL is permitted.
 * @return 1 on success, 0 on error.
 */
int BN_mod_sub(BIGNUM *r, const BIGNUM *a, const BIGNUM *b, const BIGNUM *m, BN_CTX *ctx);

/**
 * Multiply by a word in modular arithmetic: r = a * w mod m.
 *
 * This function is not in OpenSSL. The EC code uses it for the small
 * factors 2, 3, 4 and 8 of the point formulas.
 *
 * @param r Receives the result, 0 <= r < m. r can be a.
 * @param a The number.
 * @param w The word.
 * @param m The modulus. It must be positive.
 * @return 1 on success, 0 on failure.
 */
int BN_mod_mul_word(BIGNUM *r, const BIGNUM *a, BN_ULONG w, const BIGNUM *m);

/**
 * Multiply modulo m: r = (a * b) mod m.
 *
 * @param r Receives the result, 0 to m - 1.
 * @param a First value.
 * @param b Second value.
 * @param m The modulus.
 * @param ctx Not used. NULL is permitted.
 * @return 1 on success, 0 on error.
 */
int BN_mod_mul(BIGNUM *r, const BIGNUM *a, const BIGNUM *b, const BIGNUM *m, BN_CTX *ctx);

/**
 * Get the inverse modulo m: r * a = 1 mod m.
 *
 * @param r Receives the inverse.
 * @param a The value.
 * @param m The modulus.
 * @return 1 on success, 0 if a has no inverse modulo m.
 */
int BN_mod_inverse(BIGNUM *r, const BIGNUM *a, const BIGNUM *m);

/**
 * Square modulo m: r = a^2 mod m.
 *
 * @param r Receives the result.
 * @param a The value.
 * @param m The modulus.
 * @param ctx Not used. NULL is permitted.
 * @return 1 on success, 0 on error.
 */
int BN_mod_sqr(BIGNUM *r, const BIGNUM *a, const BIGNUM *m, BN_CTX *ctx);

/**
 * Get a square root modulo a prime: r^2 = a mod p.
 *
 * @param r Receives the root. If NULL, the function makes a new BIGNUM.
 * @param a The value.
 * @param p An odd prime.
 * @param ctx Not used. NULL is permitted.
 * @return The root, or NULL if a has no square root modulo p.
 */
BIGNUM *BN_mod_sqrt(BIGNUM *r, const BIGNUM *a, const BIGNUM *p, BN_CTX *ctx);

/**
 * Set a BIGNUM to a random value with RAND_bytes().
 *
 * @param rnd Receives the value.
 * @param bits Number of bits.
 * @param top BN_RAND_TOP_ANY, BN_RAND_TOP_ONE (the highest bit is 1) or BN_RAND_TOP_TWO (the two highest bits are 1).
 * @param bottom BN_RAND_BOTTOM_ANY, or BN_RAND_BOTTOM_ODD for an odd value.
 * @return 1 on success, 0 on error.
 */
int BN_rand(BIGNUM *rnd, int bits, int top, int bottom);


/**
 * Make a context for the BN functions. The functions do not use it. It is here for OpenSSL compatibility.
 *
 * @return A new context, or NULL if there is no memory. Free it with BN_CTX_free().
 */
BN_CTX *BN_CTX_new(void);

/**
 * Free a context from BN_CTX_new().
 *
 * @param ctx The context, or NULL.
 */
void BN_CTX_free(BN_CTX *ctx);


/**
 * Make the elliptic curve y^2 = x^3 + ax + b over GF(p).
 *
 * @param p The prime of the field.
 * @param a Coefficient a.
 * @param b Coefficient b.
 * @param ctx Not used. NULL is permitted.
 * @return The curve, or NULL on error. Free it with EC_GROUP_free().
 */
EC_GROUP *EC_GROUP_new_curve_GFp(const BIGNUM *p, const BIGNUM *a, const BIGNUM *b, BN_CTX *ctx);

/**
 * Free a curve from EC_GROUP_new_curve_GFp().
 *
 * @param group The curve, or NULL.
 */
void EC_GROUP_free(EC_GROUP *group);

/**
 * Make a new point on a curve. The point is the point at infinity.
 *
 * @param group The curve.
 * @return The point, or NULL on error. Free it with EC_POINT_free().
 */
EC_POINT *EC_POINT_new(const EC_GROUP *group);

/**
 * Free a point from EC_POINT_new().
 *
 * @param point The point, or NULL.
 */
void EC_POINT_free(EC_POINT *point);

/**
 * Set a point from its affine coordinates (x, y).
 *
 * @param group The curve.
 * @param point Receives the coordinates.
 * @param x Coordinate x.
 * @param y Coordinate y.
 * @param ctx Not used. NULL is permitted.
 * @return 1 on success, 0 on error.
 */
int EC_POINT_set_affine_coordinates(const EC_GROUP *group, EC_POINT *point, const BIGNUM *x, const BIGNUM *y, BN_CTX *ctx);

/**
 * Get the affine coordinates (x, y) of a point.
 *
 * @param group The curve.
 * @param point The point.
 * @param x Receives coordinate x.
 * @param y Receives coordinate y.
 * @param ctx Not used. NULL is permitted.
 * @return 1 on success, 0 for the point at infinity or on error.
 */
int EC_POINT_get_affine_coordinates(const EC_GROUP *group, const EC_POINT *point, BIGNUM *x, BIGNUM *y, BN_CTX *ctx);

/**
 * Tell if a point is on a curve.
 *
 * @param group The curve.
 * @param point The point.
 * @param ctx Not used. NULL is permitted.
 * @return 1 if the point is on the curve, else 0.
 */
int EC_POINT_is_on_curve(const EC_GROUP *group, const EC_POINT *point, BN_CTX *ctx);

/**
 * Add two points: r = a + b.
 *
 * @param group The curve.
 * @param r Receives the sum. It can be a or b.
 * @param a First point.
 * @param b Second point.
 * @param ctx Not used. NULL is permitted.
 * @return 1 on success, 0 on error.
 */
int EC_POINT_add(const EC_GROUP *group, EC_POINT *r, const EC_POINT *a, const EC_POINT *b, BN_CTX *ctx);

/**
 * Multiply a point by a scalar: r = m * q.
 *
 * The calculation uses Jacobian coordinates and does one inversion.
 * When progress output is on, the function reports progress.
 *
 * @param group The curve.
 * @param r Receives the result.
 * @param n Must be NULL. The curve has no generator.
 * @param q The point.
 * @param m The scalar.
 * @param ctx Not used. NULL is permitted.
 * @return 1 on success, 0 on error.
 */
int EC_POINT_mul(const EC_GROUP *group, EC_POINT *r, const BIGNUM *n, const EC_POINT *q, const BIGNUM *m, BN_CTX *ctx);


/**
 * Get the SHA-1 digest of data.
 *
 * @param d The data.
 * @param n Number of bytes.
 * @param md Receives SHA_DIGEST_LENGTH bytes.
 * @return md.
 */
unsigned char *SHA1(const unsigned char *d, size_t n, unsigned char *md);

/**
 * Fill a buffer with random bytes.
 *
 * On Windows the source is CryptGenRandom, mixed with a fallback generator.
 * On other systems the source is /dev/urandom. If that source is not
 * available, the function uses only the fallback generator.
 *
 * @param buf Receives the bytes.
 * @param num Number of bytes.
 * @return 1 on success, 0 on error.
 */
int RAND_bytes(unsigned char *buf, int num);

#endif
