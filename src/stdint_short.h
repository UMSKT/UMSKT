/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Short names for the fixed-width integer types of <stdint.h>. All UMSKT
 * sources use these names. The public C header (include/umskt/umskt.h)
 * uses the <stdint.h> names, so that it adds no names to the programs that
 * include it.
 */

#ifndef UMSKT_STDINT_SHORT_H
#define UMSKT_STDINT_SHORT_H

// The C header, not <cstdint>: the clang-retro FreeBSD sysroot has no C++
// standard library headers.
#include <stdint.h>

typedef uint8_t u8;   /**< Unsigned 8-bit integer. */
typedef uint16_t u16; /**< Unsigned 16-bit integer. */
typedef uint32_t u32; /**< Unsigned 32-bit integer. */
typedef uint64_t u64; /**< Unsigned 64-bit integer. */
typedef int8_t s8;    /**< Signed 8-bit integer. */
typedef int16_t s16;  /**< Signed 16-bit integer. */
typedef int32_t s32;  /**< Signed 32-bit integer. */
typedef int64_t s64;  /**< Signed 64-bit integer. */

#ifdef __SIZEOF_INT128__
typedef unsigned __int128 u128; /**< Unsigned 128-bit integer, where the compiler has one. */
typedef __int128 s128;          /**< Signed 128-bit integer, where the compiler has one. */
#endif

#endif // UMSKT_STDINT_SHORT_H
