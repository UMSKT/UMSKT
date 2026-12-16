/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Access to the BINK and product data in keys.json.
 */

#include "cli.h"

/** The base-87 digits of a packed number, by value. cmake/embed_keys.cmake has the same string. */
static const char kPackDigits[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!#$%&'()*+,-./:<=>?^_`{|}";

/**
 * Change a packed number of the embedded keys.json back to decimal.
 *
 * cmake/embed_keys.cmake packs the long decimal numbers when PACK is ON:
 * "~", then 5 base-87 digits for each group of 9 decimal digits.
 *
 * @param packed The packed text, with the "~".
 * @return A new decimal string that the caller frees with free(), or NULL
 *         if the text is not a valid packed number or memory is not available.
 */
char *unpack_number(const char *packed) {
    if (!packed || packed[0] != '~') {
        return NULL;
    }
    size_t count = strlen(packed + 1);
    if (count == 0 || count % 5 != 0) {
        return NULL;
    }
    char *out = (char *)malloc(count / 5 * 9 + 1);
    if (!out) {
        return NULL;
    }
    char *q = out;
    for (const char *p = packed + 1; *p; p += 5) {
        // 87^5 - 1 is more than 2^32 - 1, so the sum has 64 bits.
        u64 group = 0;
        for (int i = 0; i < 5; i++) {
            const char *digit = strchr(kPackDigits, p[i]);
            if (!digit || p[i] == 0) {
                free(out);
                return NULL;
            }
            group = group * 87 + (u64)(digit - kPackDigits);
        }
        if (group > 999999999ul) {
            free(out);
            return NULL;
        }
        u32 value = (u32)group;
        for (int i = 8; i >= 0; i--) {
            q[i] = (char)('0' + value % 10);
            value /= 10;
        }
        q += 9;
    }
    *q = 0;
    // Remove the zeros of the padding. Keep one digit.
    char *first = out;
    while (first[0] == '0' && first[1] != 0) {
        first++;
    }
    memmove(out, first, strlen(first) + 1);
    return out;
}

/**
 * Find a value in a JSON object by its path of object keys.
 *
 * @param json Text of the JSON object.
 * @param length Length of the text.
 * @param path The object keys, from the top level down, for example
 *             {"BINK", "2E"}.
 * @param depth The number of keys in path.
 * @param out Receives the value.
 * @return 1 if the value was found, else 0.
 */
static int json_path_find(const char *json, JsonLength length, const char *const *path, int depth, JsonSpan *out) {
    JsonSpan value;
    value.p = json;
    value.n = length;
    for (int i = 0; i < depth; i++) {
        JsonSpan next;
        if (!json_object_find(value.p, value.n, path[i], &next)) {
            return 0;
        }
        value = next;
    }
    *out = value;
    return 1;
}

/**
 * Get a string from a JSON object by its path of object keys, as a new
 * string. A packed number ("~" and base-85 digits) becomes a decimal string.
 *
 * @param json Text of the JSON object.
 * @param length Length of the text.
 * @param path The object keys, from the top level down, for example
 *             {"g", "x"}.
 * @param depth The number of keys in path.
 * @param out Receives a new string that the caller frees with free().
 * @return 1 if the value was found, else 0.
 */
static int json_path_dup(const char *json, JsonLength length, const char *const *path, int depth, char **out) {
    JsonSpan value;
    if (!json_path_find(json, length, path, depth, &value)) {
        return 0;
    }
    *out = json_string_dup(&value);
    if (*out && (*out)[0] == '~') {
        char *decimal = unpack_number(*out);
        free(*out);
        *out = decimal;
    }
    return *out != NULL;
}

/**
 * Get one field of a BINK object as a new string.
 *
 * @param bink The BINK object of keys.json, from json_path_find.
 * @param field Field name, for example "p" or "g".
 * @param sub Name of a field in the field object, for example "x", or NULL.
 * @param out Receives a new string that the caller frees with free().
 * @return 1 if the field was found, else 0.
 */
static int bink_field(const JsonSpan &bink, const char *field, const char *sub, char **out) {
    const char *path[] = {field, sub};
    return json_path_dup(bink.p, bink.n, path, sub ? 2 : 1, out);
}

/**
 * Load the confirmation ID constants of one "Activation" entry of keys.json.
 *
 * @param json Text of keys.json.
 * @param length Length of the text.
 * @param name The entry name, from ConfirmationID::activationName().
 * @param out Receives the constants.
 * @return true if the entry was found and its values are valid.
 */
bool activation_load(const char *json, JsonLength length, const char *name, umskt::confid::ConfidParams &out) {
    static const char *const kDigits[6] = {"0", "1", "2", "3", "4", "5"};
    // Slots: 0 = p, 1 to 6 = x[0..5], 7 = priv, 8 = iid_key.
    char *text[9] = {NULL};
    const char *path[2] = {NULL, NULL};
    // Find the entry one time. Each search from the top skips the large
    // "Products" and "BINK" objects, which is slow on the 8086.
    const char *const entryPath[2] = {"Activation", name};
    JsonSpan entry;
    bool ok = json != NULL && name != NULL && json_path_find(json, length, entryPath, 2, &entry);
    for (int i = 0; ok && i < 9; i++) {
        int depth = 1;
        if (i == 0) {
            path[0] = "p";
        } else if (i <= 6) {
            path[0] = "x";
            path[1] = kDigits[i - 1];
            depth = 2;
        } else {
            path[0] = (i == 7) ? "priv" : "iid_key";
        }
        ok = json_path_dup(entry.p, entry.n, path, depth, &text[i]) != 0;
    }
    const char *const x[6] = {text[1], text[2], text[3], text[4], text[5], text[6]};
    ok = ok && umskt::confid::ConfidParams::fromDecimal(text[0], x, text[7], text[8], out);
    for (char *t : text) {
        free(t);
    }
    return ok;
}

/**
 * Show the products in keys.json and their BINK identifiers.
 *
 * @param json Text of keys.json.
 * @param length Length of the text.
 * @return 1 on success, 2 if keys.json has no product list.
 */
int list_products(const char *json, JsonLength length) {
    JsonSpan products;
    JsonLength cursor = 0;
    const char *key;
    JsonLength key_length;
    JsonSpan value;
    if (!json_object_find(json, length, "Products", &products)) {
        out_text("ERROR: Unable to parse keys from \n");
        return 2;
    }
    while (json_object_next(products.p, products.n, &cursor, &key, &key_length, &value)) {
        JsonSpan binks;
        JsonLength bink_cursor = 0;
        JsonSpan item;
        int first = 1;
        char name[160];
        JsonLength copy = key_length < (JsonLength)sizeof(name) - 1 ? key_length : (JsonLength)sizeof(name) - 1;
        memcpy(name, key, (size_t)copy);
        name[copy] = 0;
        outf("%s: [", name);
        if (json_object_find(value.p, value.n, "BINK", &binks)) {
            while (json_array_next(binks.p, binks.n, &bink_cursor, &item)) {
                const char *text;
                JsonLength text_len;
                char item_text[16];
                JsonLength copy_len;
                if (!json_unquote(&item, &text, &text_len)) {
                    continue;
                }
                copy_len = text_len < (JsonLength)sizeof(item_text) - 1 ? text_len : (JsonLength)sizeof(item_text) - 1;
                memcpy(item_text, text, (size_t)copy_len);
                item_text[copy_len] = 0;
                if (!first) {
                    out_text(",");
                }
                first = 0;
                out_text("\"");
                out_text(item_text);
                out_text("\"");
            }
        }
        out_text("]\n");
    }
    out_text("\n\n");
    out_text("** Please note: any BINK ID other than 2E is considered experimental at this time **\n");
    out_text("\n");
    return 1;
}

/**
 * Free the strings and set them to NULL.
 */
void CurveStrings::clear() {
    char **fields[] = {&p, &a, &b, &gx, &gy, &kx, &ky, &order, &priv};
    for (char **field : fields) {
        free(*field);
        *field = NULL;
    }
}

/**
 * Load the curve parameters of a BINK from keys.json.
 */
bool CurveStrings::load(const char *json, JsonLength length, const char *bink) {
    clear();
    // Find the BINK object one time. Each search from the top skips the
    // large "Products" object, which is slow on the 8086.
    const char *const binkPath[2] = {"BINK", bink};
    JsonSpan obj;
    if (!json_path_find(json, length, binkPath, 2, &obj) ||
        !bink_field(obj, "p", NULL, &p) ||
        !bink_field(obj, "a", NULL, &a) ||
        !bink_field(obj, "b", NULL, &b) ||
        !bink_field(obj, "g", "x", &gx) ||
        !bink_field(obj, "g", "y", &gy) ||
        !bink_field(obj, "pub", "x", &kx) ||
        !bink_field(obj, "pub", "y", &ky) ||
        !bink_field(obj, "n", NULL, &order) ||
        !bink_field(obj, "priv", NULL, &priv)) {
        clear();
        return false;
    }
    return true;
}
