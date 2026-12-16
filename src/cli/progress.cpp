/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Progress bar on the standard error output.
 */

#include "cli.h"

/** The progress bar of the CLI. pidgen.cpp uses it. */
ProgressBar g_progress;
/** Width of the progress line, in characters. */
static const unsigned PROGRESS_LINE_WIDTH = 72;

/**
 * Start a run of keys and set this bar as the progress sink of libumskt.
 */
void ProgressBar::begin(unsigned keyCount, bool verboseLayout) {
    keyIndex_ = 0;
    keyCount_ = keyCount;
    lastPercent_ = -1;
    lastPhase_ = -1;
    active_ = true;
    verboseLayout_ = verboseLayout;
    lineOpen_ = false;
    UMSKT::setProgressSink(this);
}

/**
 * Start the next key of the run.
 */
void ProgressBar::startKey(unsigned index) {
    keyIndex_ = index;
    lastPercent_ = -1;
    lastPhase_ = -1;
}

/**
 * End the run and remove this bar as the progress sink.
 */
void ProgressBar::end() {
    UMSKT::setProgressSink(NULL);
    active_ = false;
}

/**
 * Write one progress line to the standard error output. The line starts with a carriage return and is
 * padded with spaces to PROGRESS_LINE_WIDTH.
 */
void ProgressBar::writePadded(const char *body) {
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
    lineOpen_ = true;
}

/**
 * Clear the open progress line, if there is one, and put the cursor at the start of the line.
 */
void ProgressBar::clearLine() {
    if (lineOpen_) {
        writePadded("");
        err_text("\r");
        lineOpen_ = false;
    }
}

/**
 * Clear the open progress line, if there is one, start a new line, and reset the progress state.
 */
void ProgressBar::lineBreak() {
    if (!active_) {
        return;
    }
    if (lineOpen_) {
        writePadded("");
        err_text("\n");
        lineOpen_ = false;
    }
    lastPhase_ = -1;
    lastPercent_ = -1;
}

/**
 * Get the label to show for a progress phase. In the verbose layout the label of the current library
 * operation is used, if there is one.
 */
const char *ProgressBar::phaseLabel(int phase) const {
    const char *op = UMSKT::getProgressLabel();
    if (verboseLayout_ && op && op[0]) {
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
 */
void ProgressBar::drawBar(int phase, unsigned current, unsigned total) {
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
    if (lastPhase_ == phase &&
        (int)percent == lastPercent_ &&
        current != total &&
        current != 0 &&
        current != 1) {
        return;
    }
    lastPhase_ = phase;
    lastPercent_ = (int)percent;
    filled = (current * width) / total;
    body[0] = '[';
    for (i = 0; i < width; i++) {
        body[1 + i] = (i < filled) ? '#' : '-';
    }
    label = phaseLabel(phase);
    if (keyCount_ > 1) {
        snprintf(body + 1 + width, sizeof(body) - (1 + width),
                 "] %3u%% %s (%u/%u)",
                 percent, label, keyIndex_ + 1, keyCount_);
    } else {
        snprintf(body + 1 + width, sizeof(body) - (1 + width),
                 "] %3u%% %s", percent, label);
    }
    writePadded(body);
}

/**
 * Draw or break the progress line for a report from libumskt.
 */
void ProgressBar::report(int phase, unsigned current, unsigned total) {
    if (!active_) {
        return;
    }
    if (verboseLayout_ && lastPhase_ != -1 && lastPhase_ != phase) {
        lineBreak();
    }
    if (phase == UMSKT_PROGRESS_MUL ||
        phase == UMSKT_PROGRESS_GEN ||
        phase == UMSKT_PROGRESS_VERIFY) {
        drawBar(phase, current, total);
    }
}
