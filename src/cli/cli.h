/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Shared declarations of the UMSKT CLI.
 */

#ifndef UMSKT_CLI_H
#define UMSKT_CLI_H

#include "../libumskt/libumskt.h"
#include <umskt/umskt.h>
#include "../libumskt/pidgen2/PIDGEN2.h"
#include "../libumskt/pidgen3/PIDGEN3.h"
#include "../libumskt/pidgen3/BINK1998.h"
#include "../libumskt/pidgen3/BINK2002.h"
#include "../libumskt/confid/confid.h"
#include "../windows/json.h"
#include "../keys_embed.h"
#ifdef UMSKT_FREESTANDING
#include "../windows/win32_min.h"
#endif

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/** Activation algorithm for the confirmation ID. The values are the mode numbers of ConfirmationID::Generate. */
enum ACTIVATION_ALGORITHM {
    WINDOWS = 0,
    OFFICE_XP = 1,
    OFFICE_2K3 = 2,
    OFFICE_2K7 = 3,
    PLUS_DME = 4,
    OFFICE_ACC = 5
};

/** Operation that the CLI runs. */
enum MODE {
    MODE_BINK1998_GENERATE = 0,
    MODE_BINK2002_GENERATE = 1,
    MODE_CONFIRMATION_ID = 2,
    MODE_BINK1998_VALIDATE = 3,
    MODE_BINK2002_VALIDATE = 4,
    MODE_PIDGEN2_GENERATE = 5,
    MODE_PIDGEN2_VALIDATE = 6
};

/** Options from the command line. */
struct Options {
    char binkid[8];
    char keysFilename[260];
    char instid[256];
    char keyToCheck[128];
    char productid[64];
    int channelID;
    int serialMin;
    int serialMax;
    int numKeys;
    int upgrade;
    int serialSet;
    int verbose;
    int help;
    int version;
    int error;
    int list;
    int nonewlines;
    int overrideVersion;
    int nodashes;
    int progress;
    int instidFromStdin;
    int pidgen2Type;
    MODE applicationMode;
    ACTIVATION_ALGORITHM activationMode;
};

/** State of the progress bar. */
struct ProgressCtx {
    unsigned key_index;
    unsigned key_count;
    int last_percent;
    int last_phase;
    int active;
    int verbose_layout;
    int line_open;
};

/** Curve parameters of one BINK, as decimal strings from keys.json. */
struct Curve {
    char *p;
    char *a;
    char *b;
    char *gx;
    char *gy;
    char *kx;
    char *ky;
    char *order;
    char *priv;
};

/** Progress state of the CLI, defined in progress.cpp. */
extern ProgressCtx g_progress_ctx;

// output.cpp: Text output to the console.
void out_text(const char *text);
void outf(const char *fmt, ...);
void err_text(const char *text);

// progress.cpp: Progress bar on the standard error output.
void progress_clear_line(void);
void progress_callback(int phase, unsigned current, unsigned total, void *user);

// util.cpp: String parsing and file input.
int streq(const char *a, const char *b);
void upper_copy(char *dst, const char *src, int cap);
int parse_int(const char *text, int *out);
int parse_hex(const char *text, int *out);
char *json_string_dup(const JsonSpan *value);
char *read_all(const char *path, int *length);
char *read_embedded(int *length);
int read_stdin(char *dst, int cap);

// help.cpp: Usage text.
void show_help(char *argv[]);

// options.cpp: Command-line parsing.
int parse_command_line(int argc, char *argv[], Options *options);

// keysfile.cpp: Access to the BINK and product data in keys.json.
int list_products(const char *json, int length);
void curve_free(Curve *curve);
int curve_load(const char *json, int length, const char *bink, Curve *curve);

// pidgen.cpp: Product key generation and validation.
int run_keys(Options *options, const char *json, int length);

// pidgen2.cpp: PIDGEN2 key generation and validation (Windows 95, NT 4.0, Office 97).
int run_pidgen2(Options *options);

// confirmationid.cpp: Confirmation ID generation.
int run_confirmation(Options *options);

#endif // UMSKT_CLI_H
