/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Text output to the console.
 */

#include "cli.h"

/**
 * Write a text to the standard output and flush it.
 *
 * @param text Text to write. A null pointer writes nothing.
 */
void out_text(const char *text) {
    if (!text) {
        return;
    }
#ifdef UMSKT_FREESTANDING
    uint32_t wrote = 0;
    void *handle = GetStdHandle(UMSKT_STD_OUTPUT_HANDLE);
    if (handle == NULL || handle == UMSKT_INVALID_HANDLE) {
        return;
    }
    WriteFile(handle, text, (uint32_t)strlen(text), &wrote, NULL);
#else
    fputs(text, stdout);
    fflush(stdout);
#endif
}

/**
 * Format a text with printf rules and write it to the standard output.
 *
 * @param fmt Format string.
 * @param ... Values for the format string.
 */
void outf(const char *fmt, ...) {
    char buffer[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, ap);
    va_end(ap);
    out_text(buffer);
}

/**
 * Write a text to the standard error output and flush it.
 *
 * @param text Text to write. A null pointer writes nothing.
 */
void err_text(const char *text) {
    if (!text) {
        return;
    }
#ifdef UMSKT_FREESTANDING
    uint32_t wrote = 0;
    void *handle = GetStdHandle(UMSKT_STD_ERROR_HANDLE);
    if (handle == NULL || handle == UMSKT_INVALID_HANDLE) {
        return;
    }
    WriteFile(handle, text, (uint32_t)strlen(text), &wrote, NULL);
#else
    fputs(text, stderr);
    fflush(stderr);
#endif
}
