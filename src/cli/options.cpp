/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Command-line parsing.
 */

#include "cli.h"

/**
 * Set all options to their default values.
 *
 * @param options Options to set.
 */
static void options_init(Options *options) {
    memset(options, 0, sizeof(*options));
    strcpy(options->binkid, "2E");
    options->channelID = 640;
    options->serialMax = 999999;
    options->numKeys = 1;
    options->applicationMode = MODE_BINK1998_GENERATE;
    options->activationMode = WINDOWS;
}

/**
 * Parse the command-line arguments into the options. An unknown argument, or an argument without its
 * value, sets options->error.
 *
 * @param argc Number of arguments.
 * @param argv Arguments.
 * @param options Receives the options.
 * @return 1 if the arguments are correct, else 0.
 */
int parse_command_line(int argc, char *argv[], Options *options) {
    int i;
    options_init(options);
    for (i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (streq(arg, "-v") || streq(arg, "--verbose")) {
            options->verbose = 1;
            UMSKT::setDebug(1);
        } else if (streq(arg, "-h") || streq(arg, "--help")) {
            options->help = 1;
        } else if (streq(arg, "--version")) {
            options->version = 1;
        } else if (streq(arg, "-n") || streq(arg, "--number")) {
            int32_t count;
            if (i == argc - 1 || !parse_int(argv[++i], &count)) {
                options->error = 1;
                break;
            }
            options->numKeys = count;
        } else if (streq(arg, "-b") || streq(arg, "--binkid") || streq(arg, "--bink")) {
            if (i == argc - 1) {
                options->error = 1;
                break;
            }
            upper_copy(options->binkid, argv[++i], (int)sizeof(options->binkid));
        } else if (streq(arg, "-l") || streq(arg, "--list")) {
            options->list = 1;
        } else if (streq(arg, "-c") || streq(arg, "--channelid")) {
            int32_t channel;
            if (i == argc - 1 || !parse_int(argv[++i], &channel)) {
                options->error = 1;
                break;
            }
            options->channelID = channel;
        } else if (streq(arg, "-s") || streq(arg, "--serial")) {
            char *comma;
            if (i == argc - 1) {
                options->error = 1;
                break;
            }
            i++;
            comma = strchr(argv[i], ',');
            if (comma) {
                int32_t serial_min;
                int32_t serial_max;
                *comma = 0;
                if (!parse_int(argv[i], &serial_min) || !parse_int(comma + 1, &serial_max)) {
                    options->error = 1;
                } else {
                    options->serialSet = 1;
                    options->serialMin = serial_min;
                    options->serialMax = serial_max;
                }
                *comma = ',';
            } else {
                int32_t serial;
                if (!parse_int(argv[i], &serial)) {
                    options->error = 1;
                } else {
                    options->serialSet = 1;
                    options->serialMin = serial;
                    options->serialMax = serial;
                }
            }
        } else if (streq(arg, "-u") || streq(arg, "--upgrade")) {
            options->upgrade = 1;
        } else if (streq(arg, "-f") || streq(arg, "--file")) {
            if (i == argc - 1) {
                options->error = 1;
                break;
            }
            strncpy(options->keysFilename, argv[++i], sizeof(options->keysFilename) - 1);
        } else if (streq(arg, "-i") || streq(arg, "--instid")) {
            options->applicationMode = MODE_CONFIRMATION_ID;
            if (i == argc - 1 || argv[i + 1][0] == '-') {
                options->instidFromStdin = 1;
            } else {
                strncpy(options->instid, argv[++i], sizeof(options->instid) - 1);
            }
        } else if (streq(arg, "-m") || streq(arg, "--mode")) {
            char mode[32];
            if (i == argc - 1) {
                options->error = 1;
                break;
            }
            upper_copy(mode, argv[++i], (int)sizeof(mode));
            if (streq(mode, "WINDOWS")) {
                options->activationMode = WINDOWS;
            } else if (streq(mode, "OFFICEXP")) {
                options->activationMode = OFFICE_XP;
            } else if (streq(mode, "OFFICE2K3")) {
                options->activationMode = OFFICE_2K3;
            } else if (streq(mode, "OFFICE2K7")) {
                options->activationMode = OFFICE_2K7;
            } else if (streq(mode, "PLUSDME")) {
                options->activationMode = PLUS_DME;
            } else if (streq(mode, "OFFICEACC")) {
                options->activationMode = OFFICE_ACC;
            }
        } else if (streq(arg, "-p") || streq(arg, "--productid")) {
            if (i == argc - 1) {
                options->error = 1;
                break;
            }
            strncpy(options->productid, argv[++i], sizeof(options->productid) - 1);
        } else if (streq(arg, "-V") || streq(arg, "--validate")) {
            if (i == argc - 1) {
                options->error = 1;
                break;
            }
            strncpy(options->keyToCheck, argv[++i], sizeof(options->keyToCheck) - 1);
            options->applicationMode = MODE_BINK1998_VALIDATE;
        } else if (streq(arg, "-2") || streq(arg, "--pidgen2")) {
            char type[16];
            if (i == argc - 1) {
                options->error = 1;
                break;
            }
            upper_copy(type, argv[++i], (int)sizeof(type));
            if (streq(type, "RETAIL")) {
                options->pidgen2Type = PIDGEN2::KEY_RETAIL;
            } else if (streq(type, "OFFICE")) {
                options->pidgen2Type = PIDGEN2::KEY_OFFICE;
            } else if (streq(type, "OEM")) {
                options->pidgen2Type = PIDGEN2::KEY_OEM;
            } else {
                options->error = 1;
                break;
            }
            options->applicationMode = MODE_PIDGEN2_GENERATE;
        } else if (streq(arg, "-N") || streq(arg, "--nonewlines")) {
            options->nonewlines = 1;
        } else if (streq(arg, "-o") || streq(arg, "--override")) {
            options->overrideVersion = 1;
        } else if (streq(arg, "-D") || streq(arg, "--nodashes")) {
            options->nodashes = 1;
        } else if (streq(arg, "-P") || streq(arg, "--progress")) {
            options->progress = 1;
        } else {
            options->error = 1;
        }
    }
    // A key of 10, 11 or 17 digits is a PIDGEN2 key. Validate it without a BINK.
    if (options->applicationMode == MODE_BINK1998_VALIDATE) {
        char digits[PIDGEN2::OEM_DIGITS + 1];
        if (PIDGEN2::Normalize(options->keyToCheck, digits) != PIDGEN2::KEY_INVALID) {
            options->applicationMode = MODE_PIDGEN2_VALIDATE;
        }
    }
    if ((options->activationMode == OFFICE_2K3 || options->activationMode == OFFICE_2K7) &&
        (options->productid[0] == 0 || options->instid[0] == 0)) {
        options->error = 1;
    }
    return !options->error;
}
