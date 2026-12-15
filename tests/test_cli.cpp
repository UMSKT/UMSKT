/**
 * This file is a part of the UMSKT Project
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Unit tests of the CLI: the command-line parser, the number parsers and
 * the keys.json access. They replace the end-to-end runs of the program.
 */

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "cli/cli.h"
#include "test_vectors.h"

/**
 * Parse a command line, as main() does.
 *
 * @param args The arguments after the program name.
 * @param options Receives the parsed options.
 * @return The result of parse_command_line: 1 if the command line is valid, else 0.
 */
static int parse(std::vector<std::string> args, Options *options) {
    std::vector<char *> argv;
    args.insert(args.begin(), "umskt");
    for (std::string &arg : args) {
        argv.push_back(&arg[0]);
    }
    argv.push_back(nullptr);
    int result = parse_command_line((int)args.size(), argv.data(), options);
    UMSKT::setDebug(0);
    return result;
}

/**
 * With no arguments, the CLI generates one BINK1998 key with BINK 2E,
 * channel 640 and a random serial.
 */
TEST(CliOptions, Defaults) {
    Options o;
    ASSERT_EQ(parse({}, &o), 1);
    EXPECT_STREQ(o.binkid, "2E");
    EXPECT_EQ(o.channelID, 640);
    EXPECT_EQ(o.serialMin, 0);
    EXPECT_EQ(o.serialMax, 999999);
    EXPECT_EQ(o.serialSet, 0);
    EXPECT_EQ(o.numKeys, 1);
    EXPECT_EQ(o.applicationMode, MODE_BINK1998_GENERATE);
    EXPECT_EQ(o.activationMode, WINDOWS);
}

/**
 * Key generation options: BINK (changed to upper case), channel, count,
 * upgrade and the output flags.
 */
TEST(CliOptions, Generation) {
    Options o;
    ASSERT_EQ(parse({"-b", "2c", "-c", "365", "-n", "3", "-u", "-N", "-D", "-P"}, &o), 1);
    EXPECT_STREQ(o.binkid, "2C");
    EXPECT_EQ(o.channelID, 365);
    EXPECT_EQ(o.numKeys, 3);
    EXPECT_EQ(o.upgrade, 1);
    EXPECT_EQ(o.nonewlines, 1);
    EXPECT_EQ(o.nodashes, 1);
    EXPECT_EQ(o.progress, 1);
    // The help text names --binkid. --bink is the earlier spelling.
    ASSERT_EQ(parse({"--binkid", "54", "--channelid", "1", "--number", "2"}, &o), 1);
    EXPECT_STREQ(o.binkid, "54");
    ASSERT_EQ(parse({"--bink", "2C"}, &o), 1);
    EXPECT_STREQ(o.binkid, "2C");
}

/**
 * Serials: one value, or a range with a comma. The argument is not changed.
 */
TEST(CliOptions, Serial) {
    Options o;
    ASSERT_EQ(parse({"-s", "069420"}, &o), 1);
    EXPECT_EQ(o.serialSet, 1);
    EXPECT_EQ(o.serialMin, 69420);
    EXPECT_EQ(o.serialMax, 69420);
    ASSERT_EQ(parse({"-s", "1234,5678"}, &o), 1);
    EXPECT_EQ(o.serialMin, 1234);
    EXPECT_EQ(o.serialMax, 5678);
    EXPECT_EQ(parse({"-s", "x"}, &o), 0);
    EXPECT_EQ(parse({"-s", "1,x"}, &o), 0);
}

/**
 * Confirmation IDs: -i with an argument, -i without one (standard input),
 * the modes, and the product ID that Office 2003 and 2007 need.
 */
TEST(CliOptions, ConfirmationID) {
    Options o;
    ASSERT_EQ(parse({"-i", "253286028742154311079061239762245184619981623171292574"}, &o), 1);
    EXPECT_EQ(o.applicationMode, MODE_CONFIRMATION_ID);
    EXPECT_STREQ(o.instid, "253286028742154311079061239762245184619981623171292574");
    EXPECT_EQ(o.instidFromStdin, 0);

    ASSERT_EQ(parse({"-i", "-m", "plusdme"}, &o), 1);
    EXPECT_EQ(o.instidFromStdin, 1);
    EXPECT_EQ(o.activationMode, PLUS_DME);

    EXPECT_EQ(parse({"-i", "123", "-m", "OFFICE2K7"}, &o), 0) << "Office 2007 needs a product ID";
    ASSERT_EQ(parse({"-i", "123", "-m", "OFFICE2K7", "-p", "81599-864-7510697-65628"}, &o), 1);
    EXPECT_EQ(o.activationMode, OFFICE_2K7);
    EXPECT_STREQ(o.productid, "81599-864-7510697-65628");
}

/**
 * -V selects BINK validation, or PIDGEN2 validation for a key of 10, 11 or 17 digits.
 */
TEST(CliOptions, Validate) {
    Options o;
    ASSERT_EQ(parse({"-V", "7KWK7-9W7H4-T64D6-DB8V7-BW7MW"}, &o), 1);
    EXPECT_EQ(o.applicationMode, MODE_BINK1998_VALIDATE);
    ASSERT_EQ(parse({"-V", "111-1111111"}, &o), 1);
    EXPECT_EQ(o.applicationMode, MODE_PIDGEN2_VALIDATE);
    ASSERT_EQ(parse({"-V", "06099-OEM-0009516-11111"}, &o), 1);
    EXPECT_EQ(o.applicationMode, MODE_PIDGEN2_VALIDATE);
}

/**
 * --pidgen2 selects PIDGEN2 generation and its key type.
 */
TEST(CliOptions, Pidgen2) {
    Options o;
    ASSERT_EQ(parse({"--pidgen2", "oem"}, &o), 1);
    EXPECT_EQ(o.applicationMode, MODE_PIDGEN2_GENERATE);
    EXPECT_EQ(o.pidgen2Type, PIDGEN2::KEY_OEM);
    ASSERT_EQ(parse({"-2", "Office"}, &o), 1);
    EXPECT_EQ(o.pidgen2Type, PIDGEN2::KEY_OFFICE);
    EXPECT_EQ(parse({"-2", "bogus"}, &o), 0);
}

/**
 * Unknown options and options without their argument are errors. --help and
 * --version are not errors.
 */
TEST(CliOptions, ErrorsHelpAndVersion) {
    Options o;
    EXPECT_EQ(parse({"--bogus"}, &o), 0);
    EXPECT_EQ(o.error, 1);
    EXPECT_EQ(parse({"-n"}, &o), 0);
    EXPECT_EQ(parse({"-n", "x"}, &o), 0);
    EXPECT_EQ(parse({"-b"}, &o), 0);
    ASSERT_EQ(parse({"-h"}, &o), 1);
    EXPECT_EQ(o.help, 1);
    ASSERT_EQ(parse({"--version"}, &o), 1);
    EXPECT_EQ(o.version, 1);
}

/**
 * parse_int: decimal with an optional minus sign. Parsing stops at the first
 * character that is not a digit.
 */
TEST(CliUtil, ParseInt) {
    s32 v = 0;
    ASSERT_EQ(parse_int("640", &v), 1);
    EXPECT_EQ(v, 640);
    ASSERT_EQ(parse_int("-5", &v), 1);
    EXPECT_EQ(v, -5);
    ASSERT_EQ(parse_int("12abc", &v), 1);
    EXPECT_EQ(v, 12);
    EXPECT_EQ(parse_int("", &v), 0);
    EXPECT_EQ(parse_int("abc", &v), 0);
    EXPECT_EQ(parse_int(nullptr, &v), 0);
}

/**
 * parse_hex: hexadecimal without a prefix, in upper or lower case.
 */
TEST(CliUtil, ParseHex) {
    s32 v = 0;
    ASSERT_EQ(parse_hex("2E", &v), 1);
    EXPECT_EQ(v, 0x2E);
    ASSERT_EQ(parse_hex("ff", &v), 1);
    EXPECT_EQ(v, 0xFF);
    EXPECT_EQ(parse_hex("zz", &v), 0);
    EXPECT_EQ(parse_hex(nullptr, &v), 0);
}

/**
 * streq and upper_copy: string equality, and a copy in upper case that the
 * buffer size limits.
 */
TEST(CliUtil, Strings) {
    char buf[4];
    EXPECT_TRUE(streq("abc", "abc"));
    EXPECT_FALSE(streq("abc", "abd"));
    upper_copy(buf, "2e", (int)sizeof(buf));
    EXPECT_STREQ(buf, "2E");
    upper_copy(buf, "abcdef", (int)sizeof(buf));
    EXPECT_STREQ(buf, "ABC");
}

/**
 * The embedded keys.json has the BINK 2E curve with the known values. An
 * unknown BINK gives an error.
 */
TEST(CliKeysFile, EmbeddedCurve) {
    JsonLength length = 0;
    const char *json = read_embedded(&length);
    ASSERT_NE(json, nullptr);
    ASSERT_GT(length, 0);

    CurveStrings curve;
    ASSERT_TRUE(curve.load(json, length, "2E"));
    EXPECT_STREQ(curve.p, kBink2E.p);
    EXPECT_STREQ(curve.gx, kBink2E.gx);
    EXPECT_STREQ(curve.ky, kBink2E.ky);
    EXPECT_STREQ(curve.order, kBink2E.n);
    EXPECT_STREQ(curve.priv, kBink2E.priv);

    // A failed load frees the strings of the earlier load.
    EXPECT_FALSE(curve.load(json, length, "ZZ"));
    EXPECT_EQ(curve.p, nullptr);
    EXPECT_EQ(curve.priv, nullptr);
}

/**
 * The embedded keys.json has the three "Activation" entries. Their
 * constants are the same as the test vectors, and each mode finds its
 * entry. An unknown entry gives an error.
 */
TEST(CliKeysFile, EmbeddedActivation) {
    JsonLength length = 0;
    const char *json = read_embedded(&length);
    ASSERT_NE(json, nullptr);

    const TestActivation *all[] = {&kActWindows, &kActOffice, &kActPlusDme};
    for (const TestActivation *act : all) {
        umskt::confid::ConfidParams fromFile{}, fromVector{};
        ASSERT_TRUE(activation_load(json, length, act->name, fromFile)) << act->name;
        ASSERT_TRUE(umskt::confid::ConfidParams::fromDecimal(act->p, act->x, act->priv, act->iidKey, fromVector));
        EXPECT_EQ(memcmp(&fromFile, &fromVector, sizeof(fromFile)), 0) << act->name;
    }
    for (int mode = 0; mode <= 5; mode++) {
        umskt::confid::ConfidParams params{};
        EXPECT_TRUE(activation_load(json, length, ConfirmationID::activationName((ConfidMode)mode), params))
            << "mode " << mode;
    }
    umskt::confid::ConfidParams params{};
    EXPECT_FALSE(activation_load(json, length, "Windows 98", params));
    EXPECT_FALSE(activation_load(json, length, nullptr, params));
}

/**
 * unpack_number changes a packed number of the embedded keys.json back to
 * decimal. The packed texts are the output of cmake/embed_keys.cmake with
 * PACK=ON. Text that is not valid gives NULL.
 */
TEST(CliKeysFile, UnpackNumber) {
    char *p = unpack_number("~0YShd2hV'DHPch^B_L8n3vs`pE1&H^GsaoWE^H7<4)-aK7{AYX2:?9GCVuZ`G'-=f");
    ASSERT_NE(p, nullptr);
    EXPECT_STREQ(p, kBink2E.p);
    free(p);
    p = unpack_number("~0000100000");
    ASSERT_NE(p, nullptr);
    EXPECT_STREQ(p, "1000000000");
    free(p);
    p = unpack_number("~00000");
    ASSERT_NE(p, nullptr);
    EXPECT_STREQ(p, "0");
    free(p);
    EXPECT_EQ(unpack_number("~}}}}}"), nullptr);   // A group of 10^9 or more.
    p = unpack_number("~Hdp-/");
    ASSERT_NE(p, nullptr);
    EXPECT_STREQ(p, "999999999"); // The largest group.
    free(p);
    EXPECT_EQ(unpack_number("~0000"), nullptr);    // Not a multiple of 5 digits.
    EXPECT_EQ(unpack_number("~000\\0"), nullptr); // Not a base-87 digit.
    EXPECT_EQ(unpack_number("~"), nullptr);
    EXPECT_EQ(unpack_number("12345"), nullptr);
    EXPECT_EQ(unpack_number(nullptr), nullptr);
}

/**
 * Each MODE has one command. Only the PIDGEN2 commands run without keys.json.
 */
TEST(CliCommands, TableCoversEveryMode) {
    const MODE modes[] = {MODE_BINK1998_GENERATE, MODE_BINK2002_GENERATE, MODE_CONFIRMATION_ID,
                          MODE_BINK1998_VALIDATE, MODE_BINK2002_VALIDATE, MODE_PIDGEN2_GENERATE,
                          MODE_PIDGEN2_VALIDATE};
    for (MODE mode : modes) {
        const Command *command = find_command(mode);
        ASSERT_NE(command, nullptr) << "mode " << (int)mode;
        EXPECT_EQ(command->mode, mode);
        EXPECT_NE(command->run, nullptr);
        bool pidgen2 = mode == MODE_PIDGEN2_GENERATE || mode == MODE_PIDGEN2_VALIDATE;
        EXPECT_EQ(command->usesKeysFile, !pidgen2) << "mode " << (int)mode;
    }
    EXPECT_EQ(find_command((MODE)99), nullptr);
}

/**
 * read_all gives NULL for a file that does not exist.
 */
TEST(CliKeysFile, MissingFile) {
    JsonLength length = 0;
    EXPECT_EQ(read_all("/nonexistent/keys.json", &length), nullptr);
}
