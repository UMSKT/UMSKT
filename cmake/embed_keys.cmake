# This file is a part of the UMSKT Project
#
# Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# Put keys.json into the program as a C++ string. The script removes the
# whitespace outside the JSON strings first, so the string is smaller.
#
# With -DPACK=ON the script also packs each decimal number of 10 or more
# digits. The 16-bit MS-DOS build needs this: the text must be smaller than
# 64 KiB. A packed number is "~" and then 5 characters for each group of 9
# decimal digits (the first group is padded with zeros). The 5 characters are
# the group value in base 87, most significant first (87^5 > 10^9). The
# digit characters are in PACK_DIGITS below.
# unpack_number() in src/cli/keysfile.cpp is the decoder.
#
#   cmake -DINPUT=keys.json -DOUTPUT=keys_embed.cpp [-DPACK=ON] -P embed_keys.cmake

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
if (PACK)
    # The base-87 digit characters, by value. The same string is in
    # src/cli/keysfile.cpp. It has no quote and no backslash (JSON), and no
    # ";", "[", "]" and "@" (CMake lists and the placeholders above).
    set(PACK_DIGITS "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!#$%&'()*+,-./:<=>?^_`{|}")
    string(LENGTH "${PACK_DIGITS}" PACK_BASE)
    if (NOT PACK_BASE EQUAL 87)
        message(FATAL_ERROR "embed_keys.cmake: the digit string must have 87 characters, not ${PACK_BASE}")
    endif()

    set(PACKED_TOKENS "")
    foreach (TOKEN IN LISTS KEYS_TOKENS)
        if (TOKEN MATCHES "^\"([0-9][0-9][0-9][0-9][0-9][0-9][0-9][0-9][0-9][0-9]+)\"$")
            set(DIGITS "${CMAKE_MATCH_1}")
            # Pad to a multiple of 9 digits.
            string(LENGTH "${DIGITS}" COUNT)
            math(EXPR PAD "(9 - ${COUNT} % 9) % 9")
            string(REPEAT "0" ${PAD} ZEROS)
            set(DIGITS "${ZEROS}${DIGITS}")
            string(LENGTH "${DIGITS}" COUNT)
            set(PACKED "\"~")
            math(EXPR LAST "${COUNT} - 9")
            foreach (START RANGE 0 ${LAST} 9)
                string(SUBSTRING "${DIGITS}" ${START} 9 GROUP)
                # math() needs a number without leading zeros. (REGEX REPLACE
                # is not used: it applies "^" again after each match.)
                string(REGEX MATCH "[1-9][0-9]*" GROUP "${GROUP}")
                if (GROUP STREQUAL "")
                    set(GROUP 0)
                endif()
                set(CHARS "")
                foreach (I RANGE 4)
                    math(EXPR DIGIT "${GROUP} % 87")
                    math(EXPR GROUP "${GROUP} / 87")
                    string(SUBSTRING "${PACK_DIGITS}" ${DIGIT} 1 CHAR)
                    set(CHARS "${CHAR}${CHARS}")
                endforeach()
                string(APPEND PACKED "${CHARS}")
            endforeach()
            string(APPEND PACKED "\"")
            list(APPEND PACKED_TOKENS "${PACKED}")
        else()
            list(APPEND PACKED_TOKENS "${TOKEN}")
        endif()
    endforeach()
    set(KEYS_TOKENS "${PACKED_TOKENS}")
endif()
list(JOIN KEYS_TOKENS "" KEYS_MIN)
string(REPLACE "@UMSKT_SEMICOLON@" ";" KEYS_MIN "${KEYS_MIN}")
string(REPLACE "@UMSKT_LBRACKET@" "[" KEYS_MIN "${KEYS_MIN}")
string(REPLACE "@UMSKT_RBRACKET@" "]" KEYS_MIN "${KEYS_MIN}")
string(REPLACE "@UMSKT_SEMICOLON@" ";" KEYS "${KEYS}")
string(REPLACE "@UMSKT_LBRACKET@" "[" KEYS "${KEYS}")
string(REPLACE "@UMSKT_RBRACKET@" "]" KEYS "${KEYS}")

string(LENGTH "${KEYS}" KEYS_LENGTH)
string(LENGTH "${KEYS_MIN}" KEYS_MIN_LENGTH)
message(STATUS "[UMSKT] keys.json: ${KEYS_LENGTH} bytes, embedded: ${KEYS_MIN_LENGTH} bytes")

file(WRITE "${OUTPUT}" [=[extern const char umskt_keys_json[] = R"UMSKTJSON(]=] "${KEYS_MIN}" [=[)UMSKTJSON";
extern const long umskt_keys_json_size = (long)(sizeof(umskt_keys_json) - 1);
]=])
