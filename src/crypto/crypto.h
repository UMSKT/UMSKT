/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * The class model of the UMSKT crypto code: big numbers, elliptic curves
 * over GF(p), curve points, SHA-1 and random bytes.
 *
 * The classes wrap the C functions of mini_openssl.h. They do not use the
 * C++ standard library, exceptions or RTTI, so the freestanding Windows
 * and MS-DOS builds can use them. Each object owns its C object and frees
 * it in its destructor.
 *
 * Error model: an operation that fails returns false (or an empty
 * object). ok() tells if an object holds a valid C object.
 */

#ifndef UMSKT_CRYPTO_H
#define UMSKT_CRYPTO_H

#include <stddef.h>
#include <stdint.h>

#include "mini_openssl.h"
#include "../byteorder.h"

namespace umskt {

/**
 * A free function for a C object of type T, as a compile-time value.
 *
 * The concept is true when Free can be called with a T pointer.
 */
template <class T, auto Free>
concept FreeFunctionFor = requires(T *p) { Free(p); };

/**
 * Ownership of one C object of type T, freed with Free (a mixin base).
 *
 * The class gives move, release, reset and destruction once for every class
 * that wraps a C crypto object. It cannot be copied: a derived class that
 * can copy its value (BigNum) adds its own copy operations.
 *
 * @tparam T The C type, for example BIGNUM.
 * @tparam Free The function that frees a T, for example BN_free.
 */
template <class T, auto Free>
    requires FreeFunctionFor<T, Free>
class OwnedHandle {
public:
    /**
     * Find if the object is present.
     *
     * @return true if this owns an object.
     */
    bool ok() const { return h_ != nullptr; }

protected:
    /** Own nothing. */
    OwnedHandle() = default;

    /**
     * Take the ownership of an object.
     *
     * @param p The object, or NULL.
     */
    explicit OwnedHandle(T *p) : h_(p) {}

    /** Free the object. */
    ~OwnedHandle() { reset(); }

    OwnedHandle(const OwnedHandle &) = delete;
    OwnedHandle &operator=(const OwnedHandle &) = delete;

    /**
     * Take the object of another handle. The other handle becomes empty.
     *
     * @param other The handle to move from.
     */
    OwnedHandle(OwnedHandle &&other) noexcept : h_(other.release()) {}

    /**
     * Free the own object and take the object of another handle.
     *
     * @param other The handle to move from.
     * @return This handle.
     */
    OwnedHandle &operator=(OwnedHandle &&other) noexcept {
        if (this != &other) {
            reset(other.release());
        }
        return *this;
    }

    /**
     * Free the own object and own a new one.
     *
     * @param p The new object, or NULL.
     */
    void reset(T *p = nullptr) {
        if (h_) {
            Free(h_);
        }
        h_ = p;
    }

    /**
     * Give up the ownership without freeing.
     *
     * @return The object, or NULL. The caller must free it.
     */
    T *release() {
        T *p = h_;
        h_ = nullptr;
        return p;
    }

    /**
     * Get the object.
     *
     * @return The object, or NULL.
     */
    T *handle() const { return h_; }

private:
    T *h_ = nullptr;
};

class EllipticCurve;
class EcPoint;

/**
 * An integer of any size, not negative in normal use.
 */
class BigNum : public OwnedHandle<BIGNUM, BN_free> {
public:
    /** One word of a BigNum: 32 bits. */
    typedef BN_ULONG Word;

    /**
     * Make a BigNum with the value 0.
     */
    BigNum();

    /**
     * Make a BigNum with the value of one word.
     *
     * @param value Start value.
     */
    explicit BigNum(Word value);

    /**
     * Make a copy of a BigNum.
     *
     * @param other BigNum to copy.
     */
    BigNum(const BigNum &other);

    /**
     * Move the value of a BigNum into a new BigNum. The other BigNum
     * becomes empty.
     *
     * @param other BigNum to move.
     */
    BigNum(BigNum &&other) noexcept = default;

    /**
     * Free the value.
     */
    ~BigNum() = default;

    /**
     * Copy the value of a BigNum into this BigNum.
     *
     * @param other BigNum to copy.
     * @return This BigNum.
     */
    BigNum &operator=(const BigNum &other);

    /**
     * Move the value of a BigNum into this BigNum. The other BigNum
     * becomes empty.
     *
     * @param other BigNum to move.
     * @return This BigNum.
     */
    BigNum &operator=(BigNum &&other) noexcept = default;

    /**
     * Read a decimal number.
     *
     * @param text Decimal digits, with no sign.
     * @return The number. The result is empty (not ok()) if the text is not valid.
     */
    static BigNum fromDecimal(const char *text);

    /**
     * Read an unsigned number with the most significant byte first.
     *
     * @param bytes The bytes.
     * @param length Number of bytes.
     * @return The number.
     */
    static BigNum fromBytesBE(const uint8_t *bytes, int length);

    /**
     * Read an unsigned number with the least significant byte first.
     *
     * @param bytes The bytes.
     * @param length Number of bytes.
     * @return The number.
     */
    static BigNum fromBytesLE(const uint8_t *bytes, int length);

    /**
     * Make a number from a 64-bit unsigned integer.
     *
     * Use this function, not fromBytesLE with a pointer to an integer:
     * it gives the same value on little-endian and big-endian processors.
     *
     * @param value The value.
     * @return The number.
     */
    static BigNum fromUint64(uint64_t value);

    /**
     * Make a random number from the random source of UMSKT.
     *
     * @param bits Maximum number of bits.
     * @return A random number in [0, 2^bits).
     */
    static BigNum random(int bits);


    /**
     * Tell if the value is 0.
     *
     * @return true if the value is 0.
     */
    bool isZero() const;

    /**
     * Tell if the value is odd.
     *
     * @return true if the value is odd.
     */
    bool isOdd() const;

    /**
     * Get the number of significant bits.
     *
     * @return Number of bits. 0 for the value 0.
     */
    int numBits() const;

    /**
     * Get the number of significant bytes.
     *
     * @return Number of bytes. 0 for the value 0.
     */
    int numBytes() const;

    /**
     * Compare the magnitude with an other BigNum.
     *
     * @param other BigNum to compare with.
     * @return Less than 0, 0 or more than 0 if this value is smaller, equal or larger.
     */
    int compare(const BigNum &other) const;

    /**
     * Write the value with the least significant byte first, and fill
     * the remaining bytes with 0.
     *
     * @param out Output buffer.
     * @param length Size of the output buffer.
     * @return false if the value does not fit.
     */
    bool toBytesLE(uint8_t *out, int length) const;

    /**
     * Write the value with the most significant byte first, with no
     * leading 0 bytes.
     *
     * @param out Output buffer of at least numBytes() bytes.
     * @return Number of bytes written.
     */
    int toBytesBE(uint8_t *out) const;

    /**
     * Write the value as decimal digits.
     *
     * @param out Output buffer.
     * @param size Size of the output buffer, terminator included.
     * @return false if the digits do not fit or the conversion fails.
     */
    bool toDecimal(char *out, size_t size) const;

    /**
     * Get the low 64 bits of the value.
     *
     * @return The low 64 bits.
     */
    uint64_t low64() const;

    /**
     * Add a word to the value.
     *
     * @param w Word to add.
     * @return false on error.
     */
    bool addWord(Word w);

    /**
     * Multiply the value by a word.
     *
     * @param w Multiplier.
     * @return false on error.
     */
    bool mulWord(Word w);

    /**
     * Divide the value by a word. The value becomes the quotient.
     *
     * @param w Divisor. Must not be 0.
     * @return The remainder.
     */
    Word divWord(Word w);

    /**
     * Keep only the low bits of the value.
     *
     * @param bits Number of bits to keep.
     * @return false on error.
     */
    bool maskBits(int bits);

    /**
     * Shift the value to the left.
     *
     * @param bits Number of bits.
     * @return false on error.
     */
    bool shiftLeft(int bits);

    /**
     * Shift the value 1 bit to the right.
     *
     * @return false on error.
     */
    bool shiftRight1();

    /**
     * Add a BigNum to the value.
     *
     * @param b Value to add.
     * @return false on error.
     */
    bool add(const BigNum &b);

    /**
     * Subtract a BigNum from the value.
     *
     * @param b Value to subtract.
     * @return false on error.
     */
    bool sub(const BigNum &b);

    /**
     * Set the value to (value + b) mod m.
     *
     * @param b Value to add.
     * @param m Modulus.
     * @return false on error.
     */
    bool modAdd(const BigNum &b, const BigNum &m);

    /**
     * Set the value to (value - b) mod m.
     *
     * @param b Value to subtract.
     * @param m Modulus.
     * @return false on error.
     */
    bool modSub(const BigNum &b, const BigNum &m);

    /**
     * Set the value to (value * b) mod m.
     *
     * @param b Multiplier.
     * @param m Modulus.
     * @return false on error.
     */
    bool modMul(const BigNum &b, const BigNum &m);

    /**
     * Set the value to value^2 mod m.
     *
     * @param m Modulus.
     * @return false on error.
     */
    bool modSqr(const BigNum &m);

    /**
     * Set the value to its square root mod p.
     *
     * @param p Prime modulus.
     * @return false if the value has no square root mod p. The value is then not specified.
     */
    bool modSqrt(const BigNum &p);

    /**
     * Set the value to its inverse mod m.
     *
     * @param m Modulus.
     * @return false if the inverse does not exist.
     */
    bool modInverse(const BigNum &m);

    /**
     * Get the C object, for code that still uses the C functions.
     *
     * @return The C object. This BigNum keeps the ownership.
     */
    BIGNUM *get();

    /**
     * Get the C object, for code that still uses the C functions.
     *
     * @return The C object. This BigNum keeps the ownership.
     */
    const BIGNUM *get() const;

private:
    /**
     * Take the ownership of a C object.
     *
     * @param raw C object, or NULL for an empty BigNum.
     */
    explicit BigNum(BIGNUM *raw);
};

/**
 * An elliptic curve y^2 = x^3 + ax + b over GF(p).
 */
class EllipticCurve : public OwnedHandle<EC_GROUP, EC_GROUP_free> {
public:
    /**
     * Make an empty curve. Call init() before use.
     */
    EllipticCurve();

    /** Move a curve. The other curve becomes empty. */
    EllipticCurve(EllipticCurve &&) noexcept = default;

    /** Move a curve into this curve. The other curve becomes empty. */
    EllipticCurve &operator=(EllipticCurve &&) noexcept = default;

    /**
     * Set the curve parameters.
     *
     * @param p Prime of the field.
     * @param a Coefficient a.
     * @param b Coefficient b.
     * @return false on error.
     */
    bool init(const BigNum &p, const BigNum &a, const BigNum &b);


    /**
     * Get the C object.
     *
     * @return The C object. This curve keeps the ownership.
     */
    const EC_GROUP *get() const;
};

/**
 * A point on an EllipticCurve. The curve must stay valid while the point
 * is in use.
 */
class EcPoint : public OwnedHandle<EC_POINT, EC_POINT_free> {
public:
    /**
     * Make an empty point. Call init() before use.
     */
    EcPoint();

    /**
     * Make the point at infinity of a curve.
     *
     * @param curve The curve.
     */
    explicit EcPoint(const EllipticCurve &curve);

    /** Move a point. The other point becomes empty. */
    EcPoint(EcPoint &&) noexcept = default;

    /** Move a point into this point. The other point becomes empty. */
    EcPoint &operator=(EcPoint &&) noexcept = default;

    /**
     * Set the curve of the point. The point becomes the point at infinity.
     *
     * @param curve The curve.
     * @return false on error.
     */
    bool init(const EllipticCurve &curve);


    /**
     * Set the affine coordinates.
     *
     * @param x Coordinate x.
     * @param y Coordinate y.
     * @return false on error.
     */
    bool setAffine(const BigNum &x, const BigNum &y);

    /**
     * Get the affine coordinates.
     *
     * @param x Receives coordinate x.
     * @param y Receives coordinate y.
     * @return false for the point at infinity or on error.
     */
    bool getAffine(BigNum &x, BigNum &y) const;

    /**
     * Tell if the point is on its curve.
     *
     * @return true if the point is on the curve.
     */
    bool isOnCurve() const;

    /**
     * Set this point to a + b. This point can be a or b.
     *
     * @param a First point.
     * @param b Second point.
     * @return false on error.
     */
    bool add(const EcPoint &a, const EcPoint &b);

    /**
     * Set this point to m * q. This point can be q.
     *
     * @param q Point to multiply.
     * @param m Scalar.
     * @return false on error.
     */
    bool multiply(const EcPoint &q, const BigNum &m);

    /**
     * Get the C object.
     *
     * @return The C object. This point keeps the ownership.
     */
    const EC_POINT *get() const;

private:
    const EC_GROUP *group_ = nullptr;
};

/**
 * The SHA-1 hash function.
 */
class Sha1 {
public:
    /** Size of a digest in bytes. */
    static const int kDigestLength = SHA_DIGEST_LENGTH;

    /**
     * Calculate the SHA-1 digest of a message.
     *
     * @param data The message.
     * @param length Length of the message in bytes.
     * @param digest Receives the digest of kDigestLength bytes.
     */
    static void digest(const uint8_t *data, size_t length, uint8_t *digest);
};

/**
 * The random source of UMSKT.
 */
class Random {
public:
    /**
     * Fill a buffer with random bytes.
     *
     * @param out Output buffer.
     * @param length Number of bytes.
     * @return false on error.
     */
    static bool bytes(uint8_t *out, int length);
};

} // namespace umskt

#endif // UMSKT_CRYPTO_H
