/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Confirmation ID generation.
 */

#include "cli.h"

/**
 * Generate a confirmation ID from the installation ID in the options or from the standard input, and
 * show it.
 *
 * @param options Parsed options.
 * @param json Not used: a confirmation ID does not use keys.json.
 * @param length Not used.
 * @return Exit code of the program: 0 on success, 1 on error.
 */
int run_confirmation(Options *options, const char *json, int length) {
    (void)json;
    (void)length;
    char confirmation_id[49];
    char instid[256];
    int err;
    int i;
    int j;
    if (options->instidFromStdin || options->instid[0] == 0) {
        read_stdin(instid, (int)sizeof(instid));
    } else {
        strncpy(instid, options->instid, sizeof(instid) - 1);
        instid[sizeof(instid) - 1] = 0;
    }
    err = ConfirmationID::Generate(instid, confirmation_id, (ConfidMode)options->activationMode, options->productid, options->overrideVersion != 0);
    switch (err) {
    case ERR_TOO_SHORT:
        out_text("ERROR: Installation ID is too short.\n");
        return 1;
    case ERR_TOO_LARGE:
        out_text("ERROR: Installation ID is too long.\n");
        return 1;
    case ERR_INVALID_CHARACTER:
        out_text("ERROR: Invalid character in installation ID.\n");
        return 1;
    case ERR_INVALID_CHECK_DIGIT:
        out_text("ERROR: Installation ID checksum failed. Please check that it is typed correctly.\n");
        return 1;
    case ERR_UNKNOWN_VERSION:
        out_text("ERROR: Unknown installation ID version.\n");
        return 1;
    case ERR_UNLUCKY:
        out_text("ERROR: Unable to generate valid confirmation ID.\n");
        return 1;
    case SUCCESS:
        if (options->nodashes) {
            j = 0;
            for (i = 0; confirmation_id[i]; i++) {
                if (confirmation_id[i] != '-') {
                    confirmation_id[j++] = confirmation_id[i];
                }
            }
            confirmation_id[j] = 0;
        }
        out_text(confirmation_id);
        if (!options->nonewlines) {
            out_text("\n");
        }
        return 0;
    default:
        outf("Unknown error occurred during Confirmation ID generation: %d\n", err);
        return 1;
    }
}
