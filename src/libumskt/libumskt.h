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

#ifndef UMSKT_LIBUMSKT_H
#define UMSKT_LIBUMSKT_H

#include "../typedefs.h"
#include "../byteorder.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "../crypto/mini_openssl.h"

// Algorithm macros
#define PK_LENGTH               25
#define NULL_TERMINATOR         1

#define FIELD_BITS              384
#define FIELD_BYTES             48
#define FIELD_BITS_2003         512
#define FIELD_BYTES_2003        64

#define SHA_MSG_LENGTH_XP       (4 + 2 * FIELD_BYTES)
#define SHA_MSG_LENGTH_2003     (3 + 2 * FIELD_BYTES_2003)

#define NEXTSNBITS(field, n, offset)   (((QWORD)(field) >> (offset)) & ((1ULL << (n)) - 1))
#define FIRSTNBITS(field, n)           NEXTSNBITS((field), (n), 0)

#define HIBYTES(field, bytes)          NEXTSNBITS((QWORD)(field), ((bytes) * 8), ((bytes) * 8))
#define LOBYTES(field, bytes)          FIRSTNBITS((QWORD)(field), ((bytes) * 8))

#define BYDWORD(n)                     ((DWORD)umskt::loadLE32(n))
#define BITMASK(n)                     ((1ULL << (n)) - 1)

enum {
    UMSKT_PROGRESS_BREAK = 0,
    UMSKT_PROGRESS_MUL = 1,
    UMSKT_PROGRESS_GEN = 2,
    UMSKT_PROGRESS_VERIFY = 3
};

/**
 * A receiver of progress reports (interface).
 *
 * The library reports long operations (point multiplication, the key
 * search, validation) to one sink. A C caller uses UMSKT::setProgress with a
 * function pointer: the library then wraps the function in a sink. A C++
 * caller can derive from this class and use UMSKT::setProgressSink.
 *
 * The destructor is protected and not virtual: the library never deletes a
 * sink. The caller owns it and keeps it valid while it is set.
 */
class ProgressSink {
public:
    /**
     * Receive a progress report.
     *
     * @param phase One of UMSKT_PROGRESS_MUL, UMSKT_PROGRESS_GEN or UMSKT_PROGRESS_VERIFY.
     * @param current The completed amount of work.
     * @param total The full amount of work.
     */
    virtual void report(int phase, unsigned current, unsigned total) = 0;

    /**
     * End the current progress line, because other output follows
     * (UMSKT_PROGRESS_BREAK).
     */
    virtual void lineBreak() = 0;

protected:
    /** Only a derived class can destroy a sink. */
    ~ProgressSink() = default;
};

class UMSKT {
public:
    class PIDGEN2;
    class PIDGEN3;
    class ConfigurationID;

    /**
     * Callback that receives progress reports.
     *
     * @param phase One of the UMSKT_PROGRESS_* values. UMSKT_PROGRESS_BREAK
     *              tells the callback to end the current progress line.
     * @param current The completed amount of work.
     * @param total The full amount of work.
     * @param user The user pointer given to setProgress.
     */
    typedef void (*ProgressFn)(int phase, unsigned current, unsigned total, void *user);

#ifdef UMSKT_FREESTANDING
    static int debug_on;
#else
    static FILE *debug;
#endif
    /**
     * Turn debug output on or off.
     *
     * In hosted builds, on = 1 sends debug output to stderr. on = 0 does not change
     * the stream after it was set to stderr.
     * In freestanding builds, the value turns output on (non-zero) or off (0).
     *
     * @param on Non-zero to turn debug output on.
     */
    static void setDebug(int on);
    /**
     * Write a formatted debug message (printf format) when debug output is on.
     *
     * The function ends the current progress line before it writes.
     *
     * @param fmt The format string. NULL is ignored.
     */
    static void debugf(const char *fmt, ...);
    /**
     * Set the progress callback.
     *
     * @param fn The callback, or NULL to stop progress reports.
     * @param user A pointer that is given to each call of fn.
     */
    static void setProgress(ProgressFn fn, void *user);
    /**
     * Set the progress sink. This replaces a callback from setProgress.
     *
     * @param sink The sink, or NULL to stop progress reports. The caller
     *             keeps the ownership and keeps the sink valid while it is set.
     */
    static void setProgressSink(ProgressSink *sink);
    /**
     * Turn progress reports for elliptic curve point multiplication on or off.
     *
     * @param on Non-zero to turn the reports on.
     */
    static void setMulProgress(int on);
    /**
     * Set the phase value that point multiplication uses in its progress reports.
     *
     * @param phase One of the UMSKT_PROGRESS_* values.
     */
    static void setEcProgressPhase(int phase);
    /**
     * Set a short label for progress output. The label is cut to 23 characters.
     *
     * @param label The label, or NULL to clear it.
     */
    static void setProgressLabel(const char *label);
    /**
     * Get the current progress label.
     *
     * @return The label. It is an empty string if no label is set.
     */
    static const char *getProgressLabel(void);
    /**
     * Tell the progress callback to end the current line (UMSKT_PROGRESS_BREAK).
     *
     * The function sends the break only one time until the next progress report.
     */
    static void suspendProgressLine(void);
    /**
     * Send a progress report to the progress callback, if one is set.
     *
     * @param phase One of the UMSKT_PROGRESS_* values.
     * @param current The completed amount of work.
     * @param total The full amount of work.
     */
    static void reportProgress(int phase, unsigned current, unsigned total);
};

#endif //UMSKT_LIBUMSKT_H
