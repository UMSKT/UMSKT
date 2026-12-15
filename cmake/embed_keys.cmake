# This file is a part of the UMSKT Project
#
# Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# Put keys.json into the program as a C++ string. The script removes the
# whitespace outside the JSON strings first, so the string is smaller.
#
#   cmake -DINPUT=keys.json -DOUTPUT=keys_embed.cpp -P embed_keys.cmake

if(NOT DEFINED INPUT OR NOT DEFINED OUTPUT)
    message(FATAL_ERROR "embed_keys.cmake requires -DINPUT= and -DOUTPUT=")
endif()

file(READ "${INPUT}" KEYS)

# A CMake list uses ";" as its separator, and "[" and "]" stop the split.
# Replace them before the split and put them back after the join.
string(REPLACE ";" "@UMSKT_SEMICOLON@" KEYS "${KEYS}")
string(REPLACE "[" "@UMSKT_LBRACKET@" KEYS "${KEYS}")
string(REPLACE "]" "@UMSKT_RBRACKET@" KEYS "${KEYS}")

# Each match is one JSON string (with its escapes) or one run of characters
# that are not whitespace and not a quote. The whitespace between the
# matches is not kept.
string(REGEX MATCHALL "\"([^\"\\\\]|\\\\.)*\"|[^\" \t\r\n]+" KEYS_TOKENS "${KEYS}")
list(JOIN KEYS_TOKENS "" KEYS_MIN)
string(REPLACE "@UMSKT_SEMICOLON@" ";" KEYS_MIN "${KEYS_MIN}")
string(REPLACE "@UMSKT_LBRACKET@" "[" KEYS_MIN "${KEYS_MIN}")
string(REPLACE "@UMSKT_RBRACKET@" "]" KEYS_MIN "${KEYS_MIN}")
string(REPLACE "@UMSKT_SEMICOLON@" ";" KEYS "${KEYS}")
string(REPLACE "@UMSKT_LBRACKET@" "[" KEYS "${KEYS}")
string(REPLACE "@UMSKT_RBRACKET@" "]" KEYS "${KEYS}")

string(LENGTH "${KEYS}" KEYS_LENGTH)
string(LENGTH "${KEYS_MIN}" KEYS_MIN_LENGTH)
message(STATUS "[UMSKT] keys.json: ${KEYS_LENGTH} bytes, embedded without whitespace: ${KEYS_MIN_LENGTH} bytes")

file(WRITE "${OUTPUT}" [=[extern const char umskt_keys_json[] = R"UMSKTJSON(]=] "${KEYS_MIN}" [=[)UMSKTJSON";
extern const long umskt_keys_json_size = (long)(sizeof(umskt_keys_json) - 1);
]=])
