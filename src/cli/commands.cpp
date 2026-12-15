/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * The command table of the CLI: one entry for each MODE. To add an
 * operation, add a MODE value and one entry here.
 */

#include "cli.h"

/** The commands, one for each MODE. */
static const Command kCommands[] = {
    {MODE_BINK1998_GENERATE, true, run_bink1998_generate},
    {MODE_BINK2002_GENERATE, true, run_bink2002_generate},
    {MODE_CONFIRMATION_ID, true, run_confirmation},
    {MODE_BINK1998_VALIDATE, true, run_bink1998_validate},
    {MODE_BINK2002_VALIDATE, true, run_bink2002_validate},
    {MODE_PIDGEN2_GENERATE, false, run_pidgen2_generate},
    {MODE_PIDGEN2_VALIDATE, false, run_pidgen2_validate},
};

/**
 * Find the command of a mode.
 *
 * @param mode The mode.
 * @return The command, or NULL if no command has this mode.
 */
const Command *find_command(MODE mode) {
    for (const Command &command : kCommands) {
        if (command.mode == mode) {
            return &command;
        }
    }
    return NULL;
}
