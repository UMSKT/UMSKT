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
 * @FileCreated by Neo on 6/24/2023
 * @Maintainer Neo
 */

#ifndef UMSKT_TYPEDEFS_H
#define UMSKT_TYPEDEFS_H

// C headers, not <cstdbool> and the other C++ forms: the clang-retro FreeBSD
// sysroot has no C++ standard library headers.
#include <stdbool.h>

#include "stdint_short.h"

#ifdef DEBUG
#include <assert.h>
#elif !defined(assert)
// No assert() unless DEBUG. A file that includes <assert.h> first (for example
// a GoogleTest test) keeps the standard assert().
#define assert(x) /* nothing */
#endif

// The C interface of the library is in include/umskt/umskt.h (UMSKT_API).
// The C++ classes are internal and are not exported.

#endif //UMSKT_TYPEDEFS_H
