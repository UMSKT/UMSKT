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

#include "stdint_short.h"

namespace umskt {

/**
 * Read a 16-bit little-endian value.
 *
 * @param in The first of 2 bytes.
 * @return The value.
 */
inline u16 loadLE16(const u8 *in) {
    return (u16)(in[0] | (u16)in[1] << 8);
}

/**
 * Read a 32-bit little-endian value.
 *
 * @param in The first of 4 bytes.
 * @return The value.
 */
inline u32 loadLE32(const u8 *in) {
    return (u32)in[0] | (u32)in[1] << 8 | (u32)in[2] << 16 | (u32)in[3] << 24;
}

/**
 * Read a 64-bit little-endian value.
 *
 * @param in The first of 8 bytes.
 * @return The value.
 */
inline u64 loadLE64(const u8 *in) {
    return (u64)loadLE32(in) | (u64)loadLE32(in + 4) << 32;
}

/**
 * Write a 16-bit value as 2 little-endian bytes.
 *
 * @param out Receives 2 bytes.
 * @param value The value.
 */
inline void storeLE16(u8 *out, u16 value) {
    out[0] = (u8)value;
    out[1] = (u8)(value >> 8);
}

/**
 * Write a 32-bit value as 4 little-endian bytes.
 *
 * @param out Receives 4 bytes.
 * @param value The value.
 */
inline void storeLE32(u8 *out, u32 value) {
    out[0] = (u8)value;
    out[1] = (u8)(value >> 8);
    out[2] = (u8)(value >> 16);
    out[3] = (u8)(value >> 24);
}

/**
 * Write a 64-bit value as 8 little-endian bytes.
 *
 * @param out Receives 8 bytes.
 * @param value The value.
 */
inline void storeLE64(u8 *out, u64 value) {
    storeLE32(out, (u32)value);
    storeLE32(out + 4, (u32)(value >> 32));
}

/**
 * Read a 32-bit big-endian value (the word order of SHA-1).
 *
 * @param in The first of 4 bytes.
 * @return The value.
 */
inline u32 loadBE32(const u8 *in) {
    return (u32)in[0] << 24 | (u32)in[1] << 16 | (u32)in[2] << 8 | (u32)in[3];
}

/**
 * Write a 32-bit value as 4 big-endian bytes (the word order of SHA-1).
 *
 * @param out Receives 4 bytes.
 * @param value The value.
 */
inline void storeBE32(u8 *out, u32 value) {
    out[0] = (u8)(value >> 24);
    out[1] = (u8)(value >> 16);
    out[2] = (u8)(value >> 8);
    out[3] = (u8)value;
}

} // namespace umskt

#endif // UMSKT_BYTEORDER_H
