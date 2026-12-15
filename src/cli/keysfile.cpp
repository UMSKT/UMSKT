/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Access to the BINK and product data in keys.json.
 */

#include "cli.h"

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
static int bink_field(const char *json, int length, const char *bink, const char *field, const char *sub, char **out) {
    JsonSpan root;
    JsonSpan curve;
    JsonSpan value;
    JsonSpan nested;
    if (!json_object_find(json, length, "BINK", &root)) {
        return 0;
    }
    if (!json_object_find(root.p, root.n, bink, &curve)) {
        return 0;
    }
    if (!json_object_find(curve.p, curve.n, field, &value)) {
        return 0;
    }
    if (sub) {
        if (!json_object_find(value.p, value.n, sub, &nested)) {
            return 0;
        }
        value = nested;
    }
    *out = json_string_dup(&value);
    return *out != NULL;
}

/**
 * Show the products in keys.json and their BINK identifiers.
 *
 * @param json Text of keys.json.
 * @param length Length of the text.
 * @return 1 on success, 2 if keys.json has no product list.
 */
int list_products(const char *json, int length) {
    JsonSpan products;
    int cursor = 0;
    const char *key;
    int key_length;
    JsonSpan value;
    if (!json_object_find(json, length, "Products", &products)) {
        out_text("ERROR: Unable to parse keys from \n");
        return 2;
    }
    while (json_object_next(products.p, products.n, &cursor, &key, &key_length, &value)) {
        JsonSpan binks;
        int bink_cursor = 0;
        JsonSpan item;
        int first = 1;
        char name[160];
        int copy = key_length < (int)sizeof(name) - 1 ? key_length : (int)sizeof(name) - 1;
        memcpy(name, key, (size_t)copy);
        name[copy] = 0;
        outf("%s: [", name);
        if (json_object_find(value.p, value.n, "BINK", &binks)) {
            while (json_array_next(binks.p, binks.n, &bink_cursor, &item)) {
                const char *text;
                int text_len;
                char item_text[16];
                int copy_len;
                if (!json_unquote(&item, &text, &text_len)) {
                    continue;
                }
                copy_len = text_len < (int)sizeof(item_text) - 1 ? text_len : (int)sizeof(item_text) - 1;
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
 * Free all strings of a Curve.
 *
 * @param curve Curve to free. The structure itself is not freed.
 */
void curve_free(Curve *curve) {
    free(curve->p);
    free(curve->a);
    free(curve->b);
    free(curve->gx);
    free(curve->gy);
    free(curve->kx);
    free(curve->ky);
    free(curve->order);
    free(curve->priv);
}

/**
 * Load the curve parameters of a BINK from keys.json.
 *
 * @param json Text of keys.json.
 * @param length Length of the text.
 * @param bink BINK identifier.
 * @param curve Receives the parameters. Free them with curve_free().
 * @return 1 if all parameters were found, else 0.
 */
int curve_load(const char *json, int length, const char *bink, Curve *curve) {
    memset(curve, 0, sizeof(*curve));
    if (!bink_field(json, length, bink, "p", NULL, &curve->p) ||
        !bink_field(json, length, bink, "a", NULL, &curve->a) ||
        !bink_field(json, length, bink, "b", NULL, &curve->b) ||
        !bink_field(json, length, bink, "g", "x", &curve->gx) ||
        !bink_field(json, length, bink, "g", "y", &curve->gy) ||
        !bink_field(json, length, bink, "pub", "x", &curve->kx) ||
        !bink_field(json, length, bink, "pub", "y", &curve->ky) ||
        !bink_field(json, length, bink, "n", NULL, &curve->order) ||
        !bink_field(json, length, bink, "priv", NULL, &curve->priv)) {
        curve_free(curve);
        return 0;
    }
    return 1;
}
