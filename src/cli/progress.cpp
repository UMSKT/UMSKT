/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Progress bar on the standard error output.
 */

#include "cli.h"

/** Progress state of the CLI. pidgen.cpp also uses it. */
ProgressCtx g_progress_ctx;
/** Width of the progress line, in characters. */
static const unsigned PROGRESS_LINE_WIDTH = 72;

/**
 * Write one progress line to the standard error output. The line starts with a carriage return and is
 * padded with spaces to PROGRESS_LINE_WIDTH.
 *
 * @param body Text of the progress line.
 */
static void progress_write_padded(const char *body) {
    char line[80];
    unsigned i;
    unsigned len = 0;
    line[0] = '\r';
    while (body[len] && len < PROGRESS_LINE_WIDTH) {
        line[1 + len] = body[len];
        len++;
    }
    for (i = len; i < PROGRESS_LINE_WIDTH; i++) {
        line[1 + i] = ' ';
    }
    line[1 + PROGRESS_LINE_WIDTH] = 0;
    err_text(line);
    g_progress_ctx.line_open = 1;
}

/**
 * Clear the open progress line, if there is one, and put the cursor at the start of the line.
 */
void progress_clear_line(void) {
    if (g_progress_ctx.line_open) {
        progress_write_padded("");
        err_text("\r");
        g_progress_ctx.line_open = 0;
    }
}

/**
 * Clear the open progress line, if there is one, start a new line, and reset the progress state.
 */
static void progress_break_line(void) {
    if (g_progress_ctx.line_open) {
        progress_write_padded("");
        err_text("\n");
        g_progress_ctx.line_open = 0;
    }
    g_progress_ctx.last_phase = -1;
    g_progress_ctx.last_percent = -1;
}

/**
 * Get the label to show for a progress phase. In the verbose layout the label of the current library
 * operation is used, if there is one.
 *
 * @param phase Progress phase (UMSKT_PROGRESS_MUL, UMSKT_PROGRESS_GEN or UMSKT_PROGRESS_VERIFY).
 * @return Label text.
 */
static const char *progress_phase_label(int phase) {
    const char *op = UMSKT::getProgressLabel();
    if (g_progress_ctx.verbose_layout && op && op[0]) {
        return op;
    }
    if (phase == UMSKT_PROGRESS_GEN) {
        return "Generating key";
    }
    if (phase == UMSKT_PROGRESS_VERIFY) {
        return "Validating key";
    }
    return "Multiplying elliptic curve";
}

/**
 * Draw the progress bar for a phase. The bar is drawn again only when the phase or the percentage
 * changes.
 *
 * @param phase Progress phase.
 * @param current Current step.
 * @param total Total number of steps. If 0, nothing is drawn.
 */
static void progress_draw_bar(int phase, unsigned current, unsigned total) {
    char body[80];
    unsigned percent;
    unsigned filled;
    unsigned i;
    const unsigned width = 24;
    const char *label;
    if (total == 0) {
        return;
    }
    if (current > total) {
        current = total;
    }
    percent = (current * 100u) / total;
    if (g_progress_ctx.last_phase == phase &&
        (int)percent == g_progress_ctx.last_percent &&
        current != total &&
        current != 0 &&
        current != 1) {
        return;
    }
    g_progress_ctx.last_phase = phase;
    g_progress_ctx.last_percent = (int)percent;
    filled = (current * width) / total;
    body[0] = '[';
    for (i = 0; i < width; i++) {
        body[1 + i] = (i < filled) ? '#' : '-';
    }
    label = progress_phase_label(phase);
    if (g_progress_ctx.key_count > 1) {
        snprintf(body + 1 + width, sizeof(body) - (1 + width),
                 "] %3u%% %s (%u/%u)",
                 percent, label, g_progress_ctx.key_index + 1, g_progress_ctx.key_count);
    } else {
        snprintf(body + 1 + width, sizeof(body) - (1 + width),
                 "] %3u%% %s", percent, label);
    }
    progress_write_padded(body);
}

/**
 * Progress callback that libumskt calls during long operations. It draws or breaks the progress line.
 *
 * @param phase Progress phase, or UMSKT_PROGRESS_BREAK to end the line.
 * @param current Current step.
 * @param total Total number of steps.
 * @param user Pointer to the ProgressCtx of the CLI.
 */
void progress_callback(int phase, unsigned current, unsigned total, void *user) {
    ProgressCtx *ctx = (ProgressCtx *)user;
    if (!ctx || !ctx->active) {
        return;
    }
    if (phase == UMSKT_PROGRESS_BREAK) {
        progress_break_line();
        return;
    }
    if (ctx->verbose_layout && ctx->last_phase != -1 && ctx->last_phase != phase) {
        progress_break_line();
    }
    if (phase == UMSKT_PROGRESS_MUL ||
        phase == UMSKT_PROGRESS_GEN ||
        phase == UMSKT_PROGRESS_VERIFY) {
        progress_draw_bar(phase, current, total);
    }
}
