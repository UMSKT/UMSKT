/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * The class model of the UMSKT crypto code. Refer to crypto.h.
 */

#include "crypto.h"

#include <stdlib.h>
#include <string.h>

namespace umskt {

/* ---------------------------------------------------------------- BigNum */

/**
 * Make a BigNum with the value 0.
 */
BigNum::BigNum() : OwnedHandle(BN_new()) {}

/**
 * Make a BigNum with the value of one word.
 */
BigNum::BigNum(Word value) : OwnedHandle(BN_new()) {
    if (handle() && !BN_set_word(handle(), value)) {
        reset();
    }
}

/**
 * Take the ownership of a C object.
 */
BigNum::BigNum(BIGNUM *raw) : OwnedHandle(raw) {}

/**
 * Make a copy of a BigNum.
 */
BigNum::BigNum(const BigNum &other) : OwnedHandle(other.handle() ? BN_dup(other.handle()) : NULL) {}

/**
 * Copy the value of a BigNum into this BigNum.
 */
BigNum &BigNum::operator=(const BigNum &other) {
    if (this == &other) {
        return *this;
    }
    if (!other.handle()) {
        reset();
        return *this;
    }
    if (!handle()) {
        reset(BN_new());
    }
    if (handle() && !BN_copy(handle(), other.handle())) {
        reset();
    }
    return *this;
}

/**
 * Read a decimal number.
 */
BigNum BigNum::fromDecimal(const char *text) {
    BIGNUM *raw = NULL;
    if (!text || BN_dec2bn(&raw, text) <= 0) {
        if (raw) {
            BN_free(raw);
        }
        return BigNum((BIGNUM *)NULL);
    }
    return BigNum(raw);
}

/**
 * Read an unsigned number with the most significant byte first.
 */
BigNum BigNum::fromBytesBE(const uint8_t *bytes, int length) {
    return BigNum(BN_bin2bn(bytes, length, NULL));
}

/**
 * Read an unsigned number with the least significant byte first.
 */
BigNum BigNum::fromBytesLE(const uint8_t *bytes, int length) {
    return BigNum(BN_lebin2bn(bytes, length, NULL));
}

/**
 * Make a number from a 64-bit unsigned integer.
 */
BigNum BigNum::fromUint64(uint64_t value) {
    uint8_t bytes[8];
    storeLE64(bytes, value);
    return fromBytesLE(bytes, (int)sizeof(bytes));
}

/**
 * Make a random number from the random source of UMSKT.
 */
BigNum BigNum::random(int bits) {
    BigNum r;
    if (r.handle() && !BN_rand(r.handle(), bits, BN_RAND_TOP_ANY, BN_RAND_BOTTOM_ANY)) {
        return BigNum((BIGNUM *)NULL);
    }
    return r;
}

/**
 * Tell if the value is 0.
 */
bool BigNum::isZero() const {
    return handle() && BN_is_zero(handle());
}

/**
 * Tell if the value is odd.
 */
bool BigNum::isOdd() const {
    return handle() && BN_is_odd(handle());
}

/**
 * Get the number of significant bits.
 */
int BigNum::numBits() const {
    return handle() ? BN_num_bits(handle()) : 0;
}

/**
 * Get the number of significant bytes.
 */
int BigNum::numBytes() const {
    return handle() ? BN_num_bytes(handle()) : 0;
}

/**
 * Compare the magnitude with an other BigNum.
 */
int BigNum::compare(const BigNum &other) const {
    if (!handle() || !other.handle()) {
        return (handle() ? 1 : 0) - (other.handle() ? 1 : 0);
    }
    return BN_ucmp(handle(), other.handle());
}

/**
 * Write the value with the least significant byte first, padded with 0.
 */
bool BigNum::toBytesLE(uint8_t *out, int length) const {
    return handle() && out && BN_bn2lebinpad(handle(), out, length) == length;
}

/**
 * Write the value with the most significant byte first.
 */
int BigNum::toBytesBE(uint8_t *out) const {
    return handle() ? BN_bn2bin(handle(), out) : 0;
}

/**
 * Write the value as decimal digits.
 */
bool BigNum::toDecimal(char *out, size_t size) const {
    char *text;
    size_t length;
    if (!handle() || !out || size == 0) {
        return false;
    }
    text = BN_bn2dec(handle());
    if (!text) {
        return false;
    }
    length = strlen(text);
    if (length + 1 > size) {
        free(text);
        return false;
    }
    memcpy(out, text, length + 1);
    free(text);
    return true;
}

/**
 * Get the low 64 bits of the value.
 */
uint64_t BigNum::low64() const {
    uint8_t bytes[8];
    BigNum low(*this);
    if (!low.maskBits(64) || !low.toBytesLE(bytes, (int)sizeof(bytes))) {
        return 0;
    }
    return loadLE64(bytes);
}

/**
 * Add a word to the value.
 */
bool BigNum::addWord(Word w) {
    return handle() && BN_add_word(handle(), w);
}

/**
 * Multiply the value by a word.
 */
bool BigNum::mulWord(Word w) {
    return handle() && BN_mul_word(handle(), w);
}

/**
 * Divide the value by a word and return the remainder.
 */
BigNum::Word BigNum::divWord(Word w) {
    return handle() ? BN_div_word(handle(), w) : 0;
}

/**
 * Keep only the low bits of the value.
 */
bool BigNum::maskBits(int bits) {
    if (!handle()) {
        return false;
    }
    /* BN_mask_bits fails when the value is already smaller: that is no error here. */
    if (BN_num_bits(handle()) <= bits) {
        return true;
    }
    return BN_mask_bits(handle(), bits) != 0;
}

/**
 * Shift the value to the left.
 */
bool BigNum::shiftLeft(int bits) {
    return handle() && BN_lshift(handle(), handle(), bits);
}

/**
 * Shift the value 1 bit to the right.
 */
bool BigNum::shiftRight1() {
    return handle() && BN_rshift1(handle(), handle());
}

/**
 * Add a BigNum to the value.
 */
bool BigNum::add(const BigNum &b) {
    return handle() && b.handle() && BN_add(handle(), handle(), b.handle());
}

/**
 * Subtract a BigNum from the value.
 */
bool BigNum::sub(const BigNum &b) {
    return handle() && b.handle() && BN_sub(handle(), handle(), b.handle());
}

/**
 * Set the value to (value + b) mod m.
 */
bool BigNum::modAdd(const BigNum &b, const BigNum &m) {
    return handle() && b.handle() && m.handle() && BN_mod_add(handle(), handle(), b.handle(), m.handle(), NULL);
}

/**
 * Set the value to (value - b) mod m.
 */
bool BigNum::modSub(const BigNum &b, const BigNum &m) {
    return handle() && b.handle() && m.handle() && BN_mod_sub(handle(), handle(), b.handle(), m.handle(), NULL);
}

/**
 * Set the value to (value * b) mod m.
 */
bool BigNum::modMul(const BigNum &b, const BigNum &m) {
    return handle() && b.handle() && m.handle() && BN_mod_mul(handle(), handle(), b.handle(), m.handle(), NULL);
}

/**
 * Set the value to value^2 mod m.
 */
bool BigNum::modSqr(const BigNum &m) {
    return handle() && m.handle() && BN_mod_sqr(handle(), handle(), m.handle(), NULL);
}

/**
 * Set the value to its square root mod p.
 */
bool BigNum::modSqrt(const BigNum &p) {
    return handle() && p.handle() && BN_mod_sqrt(handle(), handle(), p.handle(), NULL) != NULL;
}

/**
 * Set the value to its inverse mod m.
 */
bool BigNum::modInverse(const BigNum &m) {
    return handle() && m.handle() && BN_mod_inverse(handle(), handle(), m.handle());
}

/**
 * Get the C object.
 */
BIGNUM *BigNum::get() {
    return handle();
}

/**
 * Get the C object.
 */
const BIGNUM *BigNum::get() const {
    return handle();
}

/* --------------------------------------------------------- EllipticCurve */

/**
 * Make an empty curve.
 */
EllipticCurve::EllipticCurve() = default;

/**
 * Set the curve parameters.
 */
bool EllipticCurve::init(const BigNum &p, const BigNum &a, const BigNum &b) {
    reset();
    if (!p.ok() || !a.ok() || !b.ok()) {
        return false;
    }
    reset(EC_GROUP_new_curve_GFp(p.get(), a.get(), b.get(), NULL));
    return ok();
}

/**
 * Get the C object.
 */
const EC_GROUP *EllipticCurve::get() const {
    return handle();
}

/* --------------------------------------------------------------- EcPoint */

/**
 * Make an empty point.
 */
EcPoint::EcPoint() = default;

/**
 * Make the point at infinity of a curve.
 */
EcPoint::EcPoint(const EllipticCurve &curve) {
    init(curve);
}

/**
 * Set the curve of the point.
 */
bool EcPoint::init(const EllipticCurve &curve) {
    reset();
    group_ = curve.get();
    if (!group_) {
        return false;
    }
    reset(EC_POINT_new(group_));
    return ok();
}

/**
 * Set the affine coordinates.
 */
bool EcPoint::setAffine(const BigNum &x, const BigNum &y) {
    return handle() && x.ok() && y.ok() &&
           EC_POINT_set_affine_coordinates(group_, handle(), x.get(), y.get(), NULL);
}

/**
 * Get the affine coordinates.
 */
bool EcPoint::getAffine(BigNum &x, BigNum &y) const {
    return handle() && x.ok() && y.ok() &&
           EC_POINT_get_affine_coordinates(group_, handle(), x.get(), y.get(), NULL);
}

/**
 * Tell if the point is on its curve.
 */
bool EcPoint::isOnCurve() const {
    return handle() && EC_POINT_is_on_curve(group_, handle(), NULL) == 1;
}

/**
 * Set this point to a + b.
 */
bool EcPoint::add(const EcPoint &a, const EcPoint &b) {
    return handle() && a.handle() && b.handle() &&
           EC_POINT_add(group_, handle(), a.handle(), b.handle(), NULL);
}

/**
 * Set this point to m * q.
 */
bool EcPoint::multiply(const EcPoint &q, const BigNum &m) {
    return handle() && q.handle() && m.ok() &&
           EC_POINT_mul(group_, handle(), NULL, q.handle(), m.get(), NULL);
}

/**
 * Get the C object.
 */
const EC_POINT *EcPoint::get() const {
    return handle();
}

/* ------------------------------------------------------------ Sha1, Random */

/**
 * Calculate the SHA-1 digest of a message.
 */
void Sha1::digest(const uint8_t *data, size_t length, uint8_t *digest) {
    SHA1(data, length, digest);
}

/**
 * Fill a buffer with random bytes.
 */
bool Random::bytes(uint8_t *out, int length) {
    return RAND_bytes(out, length) == 1;
}

} // namespace umskt
