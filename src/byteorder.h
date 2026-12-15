/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Byte order. All product keys, installation IDs and hash messages use
 * little-endian byte order. SHA-1 uses big-endian words. Every conversion between bytes and integers in
 * UMSKT uses the functions in this file. Do not copy an integer to bytes with
 * memcpy or with a pointer cast: the result is different on big-endian
 * processors (PowerPC, 68k).
 *
 * The functions use shifts only, so they are correct on all processors and
 * need no configuration.
 */

#ifndef UMSKT_BYTEORDER_H
#define UMSKT_BYTEORDER_H

#include <stdint.h>

namespace umskt {

/**
 * Read a 16-bit little-endian value.
 *
 * @param in The first of 2 bytes.
 * @return The value.
 */
inline uint16_t loadLE16(const uint8_t *in) {
    return (uint16_t)(in[0] | (uint16_t)in[1] << 8);
}

/**
 * Read a 32-bit little-endian value.
 *
 * @param in The first of 4 bytes.
 * @return The value.
 */
inline uint32_t loadLE32(const uint8_t *in) {
    return (uint32_t)in[0] | (uint32_t)in[1] << 8 | (uint32_t)in[2] << 16 | (uint32_t)in[3] << 24;
}

/**
 * Read a 64-bit little-endian value.
 *
 * @param in The first of 8 bytes.
 * @return The value.
 */
inline uint64_t loadLE64(const uint8_t *in) {
    return (uint64_t)loadLE32(in) | (uint64_t)loadLE32(in + 4) << 32;
}

/**
 * Write a 16-bit value as 2 little-endian bytes.
 *
 * @param out Receives 2 bytes.
 * @param value The value.
 */
inline void storeLE16(uint8_t *out, uint16_t value) {
    out[0] = (uint8_t)value;
    out[1] = (uint8_t)(value >> 8);
}

/**
 * Write a 32-bit value as 4 little-endian bytes.
 *
 * @param out Receives 4 bytes.
 * @param value The value.
 */
inline void storeLE32(uint8_t *out, uint32_t value) {
    out[0] = (uint8_t)value;
    out[1] = (uint8_t)(value >> 8);
    out[2] = (uint8_t)(value >> 16);
    out[3] = (uint8_t)(value >> 24);
}

/**
 * Write a 64-bit value as 8 little-endian bytes.
 *
 * @param out Receives 8 bytes.
 * @param value The value.
 */
inline void storeLE64(uint8_t *out, uint64_t value) {
    storeLE32(out, (uint32_t)value);
    storeLE32(out + 4, (uint32_t)(value >> 32));
}

/**
 * Read a 32-bit big-endian value (the word order of SHA-1).
 *
 * @param in The first of 4 bytes.
 * @return The value.
 */
inline uint32_t loadBE32(const uint8_t *in) {
    return (uint32_t)in[0] << 24 | (uint32_t)in[1] << 16 | (uint32_t)in[2] << 8 | (uint32_t)in[3];
}

/**
 * Write a 32-bit value as 4 big-endian bytes (the word order of SHA-1).
 *
 * @param out Receives 4 bytes.
 * @param value The value.
 */
inline void storeBE32(uint8_t *out, uint32_t value) {
    out[0] = (uint8_t)(value >> 24);
    out[1] = (uint8_t)(value >> 16);
    out[2] = (uint8_t)(value >> 8);
    out[3] = (uint8_t)value;
}

} // namespace umskt

#endif // UMSKT_BYTEORDER_H
