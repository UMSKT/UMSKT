/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Access to the BINK and product data in keys.json.
 */

#include "cli.h"

/**
 * Get a string from keys.json by its path of object keys, as a new string.
 *
 * @param json Text of keys.json.
 * @param length Length of the text.
 * @param path The object keys, from the top level down, for example
 *             {"BINK", "2E", "g", "x"}.
 * @param depth The number of keys in path.
 * @param out Receives a new string that the caller frees with free().
 * @return 1 if the value was found, else 0.
 */
static int json_path_dup(const char *json, JsonLength length, const char *const *path, int depth, char **out) {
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
    *out = json_string_dup(&value);
    return *out != NULL;
}

/**
 * Get one field of a BINK from keys.json as a new string.
 *
 * @param json Text of keys.json.
 * @param length Length of the text.
 * @param bink BINK identifier, for example "2E".
 * @param field Field name, for example "p" or "g".
 * @param sub Name of a field in the field object, for example "x", or NULL.
 * @param out Receives a new string that the caller frees with free().
 * @return 1 if the field was found, else 0.
 */
static int bink_field(const char *json, JsonLength length, const char *bink, const char *field, const char *sub, char **out) {
    const char *path[] = {"BINK", bink, field, sub};
    return json_path_dup(json, length, path, sub ? 4 : 3, out);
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
    const char *path[4] = {"Activation", name, NULL, NULL};
    bool ok = json != NULL && name != NULL;
    for (int i = 0; ok && i < 9; i++) {
        int depth = 3;
        if (i == 0) {
            path[2] = "p";
        } else if (i <= 6) {
            path[2] = "x";
            path[3] = kDigits[i - 1];
            depth = 4;
        } else {
            path[2] = (i == 7) ? "priv" : "iid_key";
        }
        ok = json_path_dup(json, length, path, depth, &text[i]) != 0;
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
    if (!bink_field(json, length, bink, "p", NULL, &p) ||
        !bink_field(json, length, bink, "a", NULL, &a) ||
        !bink_field(json, length, bink, "b", NULL, &b) ||
        !bink_field(json, length, bink, "g", "x", &gx) ||
        !bink_field(json, length, bink, "g", "y", &gy) ||
        !bink_field(json, length, bink, "pub", "x", &kx) ||
        !bink_field(json, length, bink, "pub", "y", &ky) ||
        !bink_field(json, length, bink, "n", NULL, &order) ||
        !bink_field(json, length, bink, "priv", NULL, &priv)) {
        clear();
        return false;
    }
    return true;
}
