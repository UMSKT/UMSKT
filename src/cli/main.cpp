/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Entry point.
 */

#include "cli.h"

/**
 * Entry point of the UMSKT CLI. Parse the arguments, load keys.json and run the selected operation.
 *
 * @param argc Number of arguments.
 * @param argv Arguments.
 * @return Exit code: 0 on success, 1 on a usage or input error, 2 if keys.json cannot be used.
 */
int main(int argc, char *argv[]) {
    Options options;
    const char *json = NULL;
    char *owned = NULL; // The text of a keys file from -f. The embedded text is not freed.
    JsonLength length = 0;
    int status;
    s32 bink_id = 0;
    if (!parse_command_line(argc, argv, &options)) {
        out_text("error parsing command line options\n");
        show_help(argv);
        return options.error ? 1 : 0;
    }
    if (options.version) {
        outf("UMSKT %s (C interface version %d)\n", UMSKT_GetVersionString(), UMSKT_GetApiVersion());
        return 0;
    }
    if (options.help) {
        show_help(argv);
        return 1;
    }
    // Commands that do not use keys.json (PIDGEN2) run now.
    const Command *command = find_command(options.applicationMode);
    if (command && !command->usesKeysFile) {
        return command->run(&options, NULL, 0);
    }
    if (options.verbose) {
        if (options.keysFilename[0] == 0) {
            out_text("Loading internal keys file\n");
        } else {
            outf("Loading keys file %s\n", options.keysFilename);
        }
    }
    if (options.keysFilename[0] == 0) {
        json = read_embedded(&length);
    } else {
        owned = read_all(options.keysFilename, &length);
        json = owned;
        if (!json) {
            outf("ERROR: File %s does not exist\n", options.keysFilename);
            return 2;
        }
    }
    if (!json) {
        outf("ERROR: Unable to parse keys from %s\n", options.keysFilename);
        return 2;
    }
    if (options.verbose) {
        if (options.keysFilename[0] == 0) {
            out_text("Loaded internal keys file successfully\n");
        } else {
            outf("Loaded keys from %s successfully\n", options.keysFilename);
        }
    }
    if (options.list) {
        status = list_products(json, length);
        free(owned);
        return status;
    }
    parse_hex(options.binkid, &bink_id);
    if (bink_id >= 0xFE) {
        out_text("ERROR: Terminal Services BINKs (FE and FF) are unsupported at this time\n");
        free(owned);
        return 1;
    }
    if (bink_id >= 0x40 && options.applicationMode != MODE_CONFIRMATION_ID) {
        options.applicationMode = (options.applicationMode == MODE_BINK1998_VALIDATE) ? MODE_BINK2002_VALIDATE : MODE_BINK2002_GENERATE;
    }
    if (options.channelID > 999) {
        out_text("ERROR: refusing to create a key with a Channel ID greater than 999\n");
        free(owned);
        return 1;
    }
    if (options.serialMin > 999999 || options.serialMin < 0 || options.serialMax < 0 || options.serialMax > 999999) {
        out_text("ERROR: refusing to create a key with a Serial not between 000000 and 999999\n");
        free(owned);
        return 1;
    }
    if (options.serialMin > options.serialMax) {
        out_text("ERROR: serial minimum cannot be greater than serial maximum\n");
        free(owned);
        return 1;
    }
    // The BINK ID can change the mode: find the command again.
    command = find_command(options.applicationMode);
    if (!command) {
        out_text("ERROR: unknown operation\n");
        free(owned);
        return 1;
    }
    status = command->run(&options, json, length);
    free(owned);
    return status;
}
