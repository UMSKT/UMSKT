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
BigNum::BigNum() : bn_(BN_new()) {}

/**
 * Make a BigNum with the value of one word.
 */
BigNum::BigNum(Word value) : bn_(BN_new()) {
    if (bn_ && !BN_set_word(bn_, value)) {
        BN_free(bn_);
        bn_ = NULL;
    }
}

/**
 * Take the ownership of a C object.
 */
BigNum::BigNum(BIGNUM *raw) : bn_(raw) {}

/**
 * Make a copy of a BigNum.
 */
BigNum::BigNum(const BigNum &other) : bn_(other.bn_ ? BN_dup(other.bn_) : NULL) {}

/**
 * Move the value of a BigNum into a new BigNum.
 */
BigNum::BigNum(BigNum &&other) noexcept : bn_(other.bn_) {
    other.bn_ = NULL;
}

/**
 * Free the value.
 */
BigNum::~BigNum() {
    if (bn_) {
        BN_free(bn_);
    }
}

/**
 * Copy the value of a BigNum into this BigNum.
 */
BigNum &BigNum::operator=(const BigNum &other) {
    if (this == &other) {
        return *this;
    }
    if (!other.bn_) {
        if (bn_) {
            BN_free(bn_);
        }
        bn_ = NULL;
        return *this;
    }
    if (!bn_) {
        bn_ = BN_new();
    }
    if (bn_ && !BN_copy(bn_, other.bn_)) {
        BN_free(bn_);
        bn_ = NULL;
    }
    return *this;
}

/**
 * Move the value of a BigNum into this BigNum.
 */
BigNum &BigNum::operator=(BigNum &&other) noexcept {
    if (this != &other) {
        if (bn_) {
            BN_free(bn_);
        }
        bn_ = other.bn_;
        other.bn_ = NULL;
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
    if (r.bn_ && !BN_rand(r.bn_, bits, BN_RAND_TOP_ANY, BN_RAND_BOTTOM_ANY)) {
        return BigNum((BIGNUM *)NULL);
    }
    return r;
}

/**
 * Tell if this BigNum holds a value.
 */
bool BigNum::ok() const {
    return bn_ != NULL;
}

/**
 * Tell if the value is 0.
 */
bool BigNum::isZero() const {
    return bn_ && BN_is_zero(bn_);
}

/**
 * Tell if the value is odd.
 */
bool BigNum::isOdd() const {
    return bn_ && BN_is_odd(bn_);
}

/**
 * Get the number of significant bits.
 */
int BigNum::numBits() const {
    return bn_ ? BN_num_bits(bn_) : 0;
}

/**
 * Get the number of significant bytes.
 */
int BigNum::numBytes() const {
    return bn_ ? BN_num_bytes(bn_) : 0;
}

/**
 * Compare the magnitude with an other BigNum.
 */
int BigNum::compare(const BigNum &other) const {
    if (!bn_ || !other.bn_) {
        return (bn_ ? 1 : 0) - (other.bn_ ? 1 : 0);
    }
    return BN_ucmp(bn_, other.bn_);
}

/**
 * Write the value with the least significant byte first, padded with 0.
 */
bool BigNum::toBytesLE(uint8_t *out, int length) const {
    return bn_ && out && BN_bn2lebinpad(bn_, out, length) == length;
}

/**
 * Write the value with the most significant byte first.
 */
int BigNum::toBytesBE(uint8_t *out) const {
    return bn_ ? BN_bn2bin(bn_, out) : 0;
}

/**
 * Write the value as decimal digits.
 */
bool BigNum::toDecimal(char *out, size_t size) const {
    char *text;
    size_t length;
    if (!bn_ || !out || size == 0) {
        return false;
    }
    text = BN_bn2dec(bn_);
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
    return bn_ && BN_add_word(bn_, w);
}

/**
 * Multiply the value by a word.
 */
bool BigNum::mulWord(Word w) {
    return bn_ && BN_mul_word(bn_, w);
}

/**
 * Divide the value by a word and return the remainder.
 */
BigNum::Word BigNum::divWord(Word w) {
    return bn_ ? BN_div_word(bn_, w) : 0;
}

/**
 * Keep only the low bits of the value.
 */
bool BigNum::maskBits(int bits) {
    if (!bn_) {
        return false;
    }
    /* BN_mask_bits fails when the value is already smaller: that is no error here. */
    if (BN_num_bits(bn_) <= bits) {
        return true;
    }
    return BN_mask_bits(bn_, bits) != 0;
}

/**
 * Shift the value to the left.
 */
bool BigNum::shiftLeft(int bits) {
    return bn_ && BN_lshift(bn_, bn_, bits);
}

/**
 * Shift the value 1 bit to the right.
 */
bool BigNum::shiftRight1() {
    return bn_ && BN_rshift1(bn_, bn_);
}

/**
 * Add a BigNum to the value.
 */
bool BigNum::add(const BigNum &b) {
    return bn_ && b.bn_ && BN_add(bn_, bn_, b.bn_);
}

/**
 * Subtract a BigNum from the value.
 */
bool BigNum::sub(const BigNum &b) {
    return bn_ && b.bn_ && BN_sub(bn_, bn_, b.bn_);
}

/**
 * Set the value to (value + b) mod m.
 */
bool BigNum::modAdd(const BigNum &b, const BigNum &m) {
    return bn_ && b.bn_ && m.bn_ && BN_mod_add(bn_, bn_, b.bn_, m.bn_, NULL);
}

/**
 * Set the value to (value - b) mod m.
 */
bool BigNum::modSub(const BigNum &b, const BigNum &m) {
    return bn_ && b.bn_ && m.bn_ && BN_mod_sub(bn_, bn_, b.bn_, m.bn_, NULL);
}

/**
 * Set the value to (value * b) mod m.
 */
bool BigNum::modMul(const BigNum &b, const BigNum &m) {
    return bn_ && b.bn_ && m.bn_ && BN_mod_mul(bn_, bn_, b.bn_, m.bn_, NULL);
}

/**
 * Set the value to value^2 mod m.
 */
bool BigNum::modSqr(const BigNum &m) {
    return bn_ && m.bn_ && BN_mod_sqr(bn_, bn_, m.bn_, NULL);
}

/**
 * Set the value to its square root mod p.
 */
bool BigNum::modSqrt(const BigNum &p) {
    return bn_ && p.bn_ && BN_mod_sqrt(bn_, bn_, p.bn_, NULL) != NULL;
}

/**
 * Set the value to its inverse mod m.
 */
bool BigNum::modInverse(const BigNum &m) {
    return bn_ && m.bn_ && BN_mod_inverse(bn_, bn_, m.bn_);
}

/**
 * Get the C object.
 */
BIGNUM *BigNum::get() {
    return bn_;
}

/**
 * Get the C object.
 */
const BIGNUM *BigNum::get() const {
    return bn_;
}

/* --------------------------------------------------------- EllipticCurve */

/**
 * Make an empty curve.
 */
EllipticCurve::EllipticCurve() : group_(NULL) {}

/**
 * Free the curve.
 */
EllipticCurve::~EllipticCurve() {
    if (group_) {
        EC_GROUP_free(group_);
    }
}

/**
 * Set the curve parameters.
 */
bool EllipticCurve::init(const BigNum &p, const BigNum &a, const BigNum &b) {
    if (group_) {
        EC_GROUP_free(group_);
        group_ = NULL;
    }
    if (!p.ok() || !a.ok() || !b.ok()) {
        return false;
    }
    group_ = EC_GROUP_new_curve_GFp(p.get(), a.get(), b.get(), NULL);
    return group_ != NULL;
}

/**
 * Tell if the curve is set.
 */
bool EllipticCurve::ok() const {
    return group_ != NULL;
}

/**
 * Get the C object.
 */
const EC_GROUP *EllipticCurve::get() const {
    return group_;
}

/* --------------------------------------------------------------- EcPoint */

/**
 * Make an empty point.
 */
EcPoint::EcPoint() : group_(NULL), point_(NULL) {}

/**
 * Make the point at infinity of a curve.
 */
EcPoint::EcPoint(const EllipticCurve &curve) : group_(NULL), point_(NULL) {
    init(curve);
}

/**
 * Free the point.
 */
EcPoint::~EcPoint() {
    if (point_) {
        EC_POINT_free(point_);
    }
}

/**
 * Set the curve of the point.
 */
bool EcPoint::init(const EllipticCurve &curve) {
    if (point_) {
        EC_POINT_free(point_);
        point_ = NULL;
    }
    group_ = curve.get();
    if (!group_) {
        return false;
    }
    point_ = EC_POINT_new(group_);
    return point_ != NULL;
}

/**
 * Tell if the point is set.
 */
bool EcPoint::ok() const {
    return point_ != NULL;
}

/**
 * Set the affine coordinates.
 */
bool EcPoint::setAffine(const BigNum &x, const BigNum &y) {
    return point_ && x.ok() && y.ok() &&
           EC_POINT_set_affine_coordinates(group_, point_, x.get(), y.get(), NULL);
}

/**
 * Get the affine coordinates.
 */
bool EcPoint::getAffine(BigNum &x, BigNum &y) const {
    return point_ && x.ok() && y.ok() &&
           EC_POINT_get_affine_coordinates(group_, point_, x.get(), y.get(), NULL);
}

/**
 * Tell if the point is on its curve.
 */
bool EcPoint::isOnCurve() const {
    return point_ && EC_POINT_is_on_curve(group_, point_, NULL) == 1;
}

/**
 * Set this point to a + b.
 */
bool EcPoint::add(const EcPoint &a, const EcPoint &b) {
    return point_ && a.point_ && b.point_ &&
           EC_POINT_add(group_, point_, a.point_, b.point_, NULL);
}

/**
 * Set this point to m * q.
 */
bool EcPoint::multiply(const EcPoint &q, const BigNum &m) {
    return point_ && q.point_ && m.ok() &&
           EC_POINT_mul(group_, point_, NULL, q.point_, m.get(), NULL);
}

/**
 * Get the C object.
 */
const EC_POINT *EcPoint::get() const {
    return point_;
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
