/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Usage text.
 */

#include "cli.h"

/**
 * Show the usage text of the CLI.
 *
 * @param argv Command-line arguments. argv[0] is the program name.
 */
void show_help(char *argv[]) {
    outf("usage: %s \n", argv[0]);
    out_text("\t-h --help\tshow this message\n");
    out_text("\t   --version\tshow the version of UMSKT\n");
    out_text("\t-v --verbose\tenable verbose output\n");
    out_text("\t-n --number\tnumber of keys to generate (defaults to 1)\n");
    out_text("\t-f --file\tspecify which keys file to load\n");
    out_text("\t-i --instid\tinstallation ID used to generate confirmation ID (reads from stdin if no argument provided)\n");
    out_text("\t-m --mode\tproduct family to activate.\n\t\t\tvalid options are \"WINDOWS\", \"OFFICEXP\", \"OFFICE2K3\", \"OFFICE2K7\", \"PLUSDME\", or \"OFFICEACC\"\n\t\t\t(defaults to \"WINDOWS\")\n");
    out_text("\t-p --productid\tthe product ID of the Program to activate. only required for Office 2K3 and Office 2K7 programs\n");
    out_text("\t-b --binkid\tspecify which BINK identifier to load (defaults to 2E)\n");
    out_text("\t-l --list\tshow which products/binks can be loaded\n");
    out_text("\t-c --channelid\tspecify which Channel Identifier to use (defaults to 640)\n");
    out_text("\t-s --serial\tspecifies a serial (eg. 123456) or comma-separated serial range\n\t\t\t(recommended for BINK2002, eg. 1234,5678) to use in the product ID (defaults to 0,999999)\n");
    out_text("\t-u --upgrade\tspecifies the Product Key will be an \"Upgrade\" version\n");
    out_text("\t-V --validate\tproduct key to validate signature\n\t\t\t(a key of 10, 11 or 17 digits is validated as a PIDGEN2 key)\n");
    out_text("\t-2 --pidgen2\tgenerate a PIDGEN2 key (Windows 95, NT 4.0, Office 97): \"RETAIL\", \"OFFICE\" or \"OEM\"\n\t\t\t(uses -c as the site ID and -s as the serial; OEM serials are 0 to 99999)\n");
    out_text("\t-N --nonewlines\tdisables newlines (for easier embedding in other apps)\n");
    out_text("\t-o --override\tDisables version check for confirmation IDs, if you need this send an issue on GitHub\n");
    out_text("\t-D --nodashes\tDisables dashes in product keys and confirmation IDs (for easier copy-pasting)\n");
    out_text("\t-P --progress\tDisplays progress bar (for long-running operations)\n");
    out_text("\n");
}
