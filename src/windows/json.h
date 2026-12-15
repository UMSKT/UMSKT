/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Walks the keys.json object shape. Strings are spans into the source buffer.
 */

#ifndef UMSKT_WIN_JSON_H
#define UMSKT_WIN_JSON_H

#include "../stdint_short.h"

/**
 * A length or offset in the JSON text. It has 32 bits on all targets, also
 * where int has 16 bits (16-bit MS-DOS), because keys.json is larger than
 * 64 KiB.
 */
typedef s32 JsonLength;

struct JsonSpan {
    const char *p;
    JsonLength n;
};

/**
 * Find a direct child of a JSON object by its key.
 *
 * @param object The object text, with the surrounding braces.
 * @param length The length of the object text in bytes.
 * @param key The key to find, NUL-terminated. Keys with escape characters are not supported.
 * @param value Receives the span of the value text.
 * @return 1 if the key is found, 0 if it is not found or the text is not valid.
 */
int json_object_find(const char *object, JsonLength length, const char *key, JsonSpan *value);

/**
 * Get the bytes of a JSON string value without the quotes.
 *
 * Escape sequences are not decoded. The bytes are not NUL-terminated.
 *
 * @param value The span of a string value.
 * @param text Receives a pointer to the first byte after the opening quote.
 * @param length Receives the number of bytes between the quotes.
 * @return 1 if the value is a string, 0 if it is not.
 */
int json_unquote(const JsonSpan *value, const char **text, JsonLength *length);

/**
 * Get the next direct child of a JSON object.
 *
 * @param object The object text, with the surrounding braces.
 * @param length The length of the object text in bytes.
 * @param cursor The position. Set it to 0 before the first call. The function updates it.
 * @param key Receives a pointer to the key bytes (not NUL-terminated).
 * @param key_length Receives the key length in bytes.
 * @param value Receives the span of the value text.
 * @return 1 if a child is returned, 0 at the end of the object or if the text is not valid.
 */
int json_object_next(const char *object, JsonLength length, JsonLength *cursor, const char **key, JsonLength *key_length, JsonSpan *value);

/**
 * Get the next element of a JSON array.
 *
 * @param array The array text, with the surrounding brackets.
 * @param length The length of the array text in bytes.
 * @param cursor The position. Set it to 0 before the first call. The function updates it.
 * @param value Receives the span of the element text.
 * @return 1 if an element is returned, 0 at the end of the array or if the text is not valid.
 */
int json_array_next(const char *array, JsonLength length, JsonLength *cursor, JsonSpan *value);

#endif
