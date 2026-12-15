/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#include "json.h"

struct JsonCursor {
    const char *begin;
    const char *p;
    const char *end;
};

/**
 * Move the cursor past spaces, tabs, carriage returns and line feeds.
 *
 * @param j The cursor.
 */
static void skip_ws(JsonCursor *j) {
    while (j->p < j->end) {
        char ch = *j->p;
        if (ch != ' ' && ch != '\t' && ch != '\n' && ch != '\r') {
            break;
        }
        j->p++;
    }
}

/**
 * Move the cursor past a JSON string, with its quotes.
 *
 * The cursor must be at the opening quote. Escaped characters are skipped.
 *
 * @param j The cursor.
 * @return 1 on success, 0 if the string has no closing quote.
 */
static int skip_string(JsonCursor *j) {
    if (j->p >= j->end || *j->p != '"') {
        return 0;
    }
    j->p++;
    while (j->p < j->end) {
        char ch = *j->p++;
        if (ch == '\\') {
            if (j->p < j->end) {
                j->p++;
            }
            continue;
        }
        if (ch == '"') {
            return 1;
        }
    }
    return 0;
}

/**
 * Move the cursor past one JSON value: a string, an object, an array or a literal.
 *
 * For objects and arrays the function counts nesting depth and skips strings.
 *
 * @param j The cursor.
 * @return 1 on success, 0 if the value is not complete.
 */
static int skip_value(JsonCursor *j) {
    skip_ws(j);
    if (j->p >= j->end) {
        return 0;
    }
    if (*j->p == '"') {
        return skip_string(j);
    }
    if (*j->p == '{' || *j->p == '[') {
        char open = *j->p;
        char close = open == '{' ? '}' : ']';
        int depth = 0;
        while (j->p < j->end) {
            if (*j->p == '"') {
                if (!skip_string(j)) {
                    return 0;
                }
                continue;
            }
            if (*j->p == open) {
                depth++;
            } else if (*j->p == close) {
                depth--;
                j->p++;
                if (depth == 0) {
                    return 1;
                }
                continue;
            }
            j->p++;
        }
        return 0;
    }
    while (j->p < j->end) {
        char ch = *j->p;
        if (ch == ',' || ch == '}' || ch == ']' || ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r') {
            break;
        }
        j->p++;
    }
    return 1;
}

/**
 * Read an object key and move the cursor past its closing quote.
 *
 * @param j The cursor.
 * @param key Receives a pointer to the key bytes (not NUL-terminated).
 * @param key_length Receives the key length in bytes.
 * @return 1 on success, 0 if no key is found or the key has an escape character.
 */
static int parse_key(JsonCursor *j, const char **key, JsonLength *key_length) {
    const char *start;
    skip_ws(j);
    if (j->p >= j->end || *j->p != '"') {
        return 0;
    }
    j->p++;
    start = j->p;
    while (j->p < j->end && *j->p != '"') {
        if (*j->p == '\\') {
            return 0;
        }
        j->p++;
    }
    if (j->p >= j->end) {
        return 0;
    }
    *key = start;
    *key_length = (JsonLength)(j->p - start);
    j->p++;
    return 1;
}

/**
 * Compare a key span with a NUL-terminated string.
 *
 * @param key The key bytes.
 * @param key_length The key length in bytes.
 * @param wanted The string to compare with.
 * @return 1 if they are equal, 0 if they are not.
 */
static int key_eq(const char *key, JsonLength key_length, const char *wanted) {
    int i = 0;
    while (wanted[i] && i < key_length) {
        if (key[i] != wanted[i]) {
            return 0;
        }
        i++;
    }
    return wanted[i] == 0 && i == key_length;
}

int json_object_find(const char *object, JsonLength length, const char *key, JsonSpan *value) {
    JsonCursor j;
    j.begin = object;
    j.p = object;
    j.end = object + length;
    skip_ws(&j);
    if (j.p >= j.end || *j.p != '{') {
        return 0;
    }
    j.p++;
    while (j.p < j.end) {
        const char *found;
        JsonLength found_len;
        skip_ws(&j);
        if (j.p < j.end && *j.p == '}') {
            return 0;
        }
        if (!parse_key(&j, &found, &found_len)) {
            return 0;
        }
        skip_ws(&j);
        if (j.p >= j.end || *j.p != ':') {
            return 0;
        }
        j.p++;
        skip_ws(&j);
        if (key_eq(found, found_len, key)) {
            const char *start = j.p;
            if (!skip_value(&j)) {
                return 0;
            }
            value->p = start;
            value->n = (JsonLength)(j.p - start);
            return 1;
        }
        if (!skip_value(&j)) {
            return 0;
        }
        skip_ws(&j);
        if (j.p < j.end && *j.p == ',') {
            j.p++;
        }
    }
    return 0;
}

int json_unquote(const JsonSpan *value, const char **text, JsonLength *length) {
    const char *p;
    const char *end;
    if (!value || value->n < 2 || value->p[0] != '"') {
        return 0;
    }
    p = value->p + 1;
    end = value->p + value->n;
    if (end[-1] != '"') {
        return 0;
    }
    *text = p;
    *length = (JsonLength)(end - p - 1);
    return 1;
}

/**
 * Get the next child of a JSON object or array. This is the shared code of
 * json_object_next and json_array_next.
 *
 * @param text The object or array text.
 * @param length The length of the text in bytes.
 * @param cursor The position. 0 means the start. The function updates it.
 * @param array 1 for an array, 0 for an object.
 * @param key Receives the key (objects only).
 * @param key_length Receives the key length (objects only).
 * @param value Receives the span of the value text.
 * @return 1 if a child is returned, 0 at the end or if the text is not valid.
 */
static int next_member(const char *text, JsonLength length, JsonLength *cursor, int array, const char **key, JsonLength *key_length, JsonSpan *value) {
    JsonCursor j;
    const char *open;
    j.begin = text;
    j.end = text + length;
    if (*cursor == 0) {
        j.p = text;
        skip_ws(&j);
        if (j.p >= j.end || *j.p != (array ? '[' : '{')) {
            return 0;
        }
        j.p++;
        *cursor = (JsonLength)(j.p - text);
    }
    j.p = text + *cursor;
    skip_ws(&j);
    if (j.p >= j.end || *j.p == (array ? ']' : '}')) {
        return 0;
    }
    if (!array) {
        if (!parse_key(&j, key, key_length)) {
            return 0;
        }
        skip_ws(&j);
        if (j.p >= j.end || *j.p != ':') {
            return 0;
        }
        j.p++;
        skip_ws(&j);
    }
    open = j.p;
    if (!skip_value(&j)) {
        return 0;
    }
    value->p = open;
    value->n = (JsonLength)(j.p - open);
    skip_ws(&j);
    if (j.p < j.end && *j.p == ',') {
        j.p++;
    }
    *cursor = (JsonLength)(j.p - text);
    return 1;
}

int json_object_next(const char *object, JsonLength length, JsonLength *cursor, const char **key, JsonLength *key_length, JsonSpan *value) {
    return next_member(object, length, cursor, 0, key, key_length, value);
}

int json_array_next(const char *array, JsonLength length, JsonLength *cursor, JsonSpan *value) {
    const char *ignored = 0;
    JsonLength ignored_len = 0;
    return next_member(array, length, cursor, 1, &ignored, &ignored_len, value);
}
