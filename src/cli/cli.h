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
#include "../libumskt/confid/confid_math.h"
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
    s32 channelID;
    s32 serialMin;
    s32 serialMax;
    s32 numKeys;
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

/**
 * The progress bar of the CLI on the standard error output. It receives the
 * progress reports of libumskt through the ProgressSink interface.
 */
class ProgressBar final : public ProgressSink {
public:
    /**
     * Start a run of keys and set this bar as the progress sink of libumskt.
     *
     * @param keyCount Number of keys in the run.
     * @param verboseLayout true to show the labels of the library operations.
     */
    void begin(unsigned keyCount, bool verboseLayout);

    /**
     * Start the next key of the run.
     *
     * @param index Index of the key, from 0.
     */
    void startKey(unsigned index);

    /** End the run and remove this bar as the progress sink. */
    void end();

    /** Clear the open progress line, if there is one. */
    void clearLine();

    /**
     * Draw the bar for a progress report.
     *
     * @param phase Progress phase.
     * @param current Current step.
     * @param total Total number of steps.
     */
    void report(int phase, unsigned current, unsigned total) override;

    /** End the open progress line, because other output follows. */
    void lineBreak() override;

private:
    /**
     * Write one progress line, padded with spaces.
     *
     * @param body Text of the line.
     */
    void writePadded(const char *body);

    /**
     * Get the label of a phase.
     *
     * @param phase Progress phase.
     * @return Label text.
     */
    const char *phaseLabel(int phase) const;

    /**
     * Draw the bar again if the phase or the percentage changed.
     *
     * @param phase Progress phase.
     * @param current Current step.
     * @param total Total number of steps. If 0, nothing is drawn.
     */
    void drawBar(int phase, unsigned current, unsigned total);

    unsigned keyIndex_ = 0;
    unsigned keyCount_ = 0;
    int lastPercent_ = -1;
    int lastPhase_ = -1;
    bool active_ = false;
    bool verboseLayout_ = false;
    bool lineOpen_ = false;
};

/**
 * Curve parameters of one BINK, as decimal strings from keys.json.
 *
 * The object owns the strings and frees them in its destructor (RAII), so
 * an early return cannot leak them. It cannot be copied.
 */
class CurveStrings {
public:
    /** Make an empty set of strings. */
    CurveStrings() = default;

    /** Free the strings. */
    ~CurveStrings() { clear(); }

    CurveStrings(const CurveStrings &) = delete;
    CurveStrings &operator=(const CurveStrings &) = delete;

    /**
     * Load the curve parameters of a BINK from keys.json. Strings from an
     * earlier load are freed first.
     *
     * @param json Text of keys.json.
     * @param length Length of the text.
     * @param bink BINK identifier, for example "2E".
     * @return true if all parameters were found. On false, all strings are NULL.
     */
    bool load(const char *json, JsonLength length, const char *bink);

    /** Free the strings and set them to NULL. */
    void clear();

    char *p = nullptr;     /**< Prime of the field. */
    char *a = nullptr;     /**< Curve coefficient a. */
    char *b = nullptr;     /**< Curve coefficient b. */
    char *gx = nullptr;    /**< Coordinate x of the generator G. */
    char *gy = nullptr;    /**< Coordinate y of the generator G. */
    char *kx = nullptr;    /**< Coordinate x of the public key K. */
    char *ky = nullptr;    /**< Coordinate y of the public key K. */
    char *order = nullptr; /**< Order n of G. */
    char *priv = nullptr;  /**< Private key k. */
};

/**
 * One operation of the CLI, as an entry of the command table.
 */
struct Command {
    MODE mode;         /**< The mode that selects this command. */
    bool usesKeysFile; /**< true if the command needs keys.json. */
    /**
     * Run the command.
     *
     * @param options Parsed options.
     * @param json Text of keys.json, or NULL if usesKeysFile is false.
     * @param length Length of the text.
     * @return Exit code of the program.
     */
    int (*run)(Options *options, const char *json, JsonLength length);
};

/** The progress bar of the CLI, defined in progress.cpp. */
extern ProgressBar g_progress;

// output.cpp: Text output to the console.
void out_text(const char *text);
void outf(const char *fmt, ...);
void err_text(const char *text);


// util.cpp: String parsing and file input.
int streq(const char *a, const char *b);
void upper_copy(char *dst, const char *src, int cap);
int parse_int(const char *text, s32 *out);
int parse_hex(const char *text, s32 *out);
char *json_string_dup(const JsonSpan *value);
char *read_all(const char *path, JsonLength *length);
const char *read_embedded(JsonLength *length);
int read_stdin(char *dst, int cap);

// help.cpp: Usage text.
void show_help(char *argv[]);

// options.cpp: Command-line parsing.
int parse_command_line(int argc, char *argv[], Options *options);

// keysfile.cpp: Access to the BINK and product data in keys.json.
int list_products(const char *json, JsonLength length);
char *unpack_number(const char *packed);
bool activation_load(const char *json, JsonLength length, const char *name, umskt::confid::ConfidParams &out);

// pidgen.cpp: PIDGEN3 product key generation and validation.
int run_bink1998_generate(Options *options, const char *json, JsonLength length);
int run_bink2002_generate(Options *options, const char *json, JsonLength length);
int run_bink1998_validate(Options *options, const char *json, JsonLength length);
int run_bink2002_validate(Options *options, const char *json, JsonLength length);

// pidgen2.cpp: PIDGEN2 key generation and validation (Windows 95, NT 4.0, Office 97).
int run_pidgen2_generate(Options *options, const char *json, JsonLength length);
int run_pidgen2_validate(Options *options, const char *json, JsonLength length);

// confirmationid.cpp: Confirmation ID generation.
int run_confirmation(Options *options, const char *json, JsonLength length);

// commands.cpp: The command table.
const Command *find_command(MODE mode);

#endif // UMSKT_CLI_H
