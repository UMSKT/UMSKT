/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * String parsing and file input.
 */

#include "cli.h"

/**
 * Compare two C strings.
 *
 * @param a First string.
 * @param b Second string.
 * @return 1 if the strings are equal, else 0.
 */
int streq(const char *a, const char *b) {
    return strcmp(a, b) == 0;
}

/**
 * Copy a string and change the letters a to z to upper case.
 *
 * @param dst Destination buffer.
 * @param src Source string. A null pointer gives an empty string.
 * @param cap Size of the destination buffer, including the terminator.
 */
void upper_copy(char *dst, const char *src, int cap) {
    int i = 0;
    if (!src) {
        dst[0] = 0;
        return;
    }
    for (; src[i] && i + 1 < cap; i++) {
        char ch = src[i];
        if (ch >= 'a' && ch <= 'z') {
            ch = (char)(ch - 32);
        }
        dst[i] = ch;
    }
    dst[i] = 0;
}

/**
 * Parse a decimal integer with an optional minus sign. Parsing stops at the first character that is
 * not a digit.
 *
 * @param text Text to parse.
 * @param out Receives the value.
 * @return 1 if one or more digits were found, else 0.
 */
int parse_int(const char *text, int32_t *out) {
    int32_t value = 0;
    int any = 0;
    int neg = 0;
    if (!text || !*text) {
        return 0;
    }
    if (*text == '-') {
        neg = 1;
        text++;
    }
    while (*text >= '0' && *text <= '9') {
        any = 1;
        value = value * 10 + (*text - '0');
        text++;
    }
    if (!any) {
        return 0;
    }
    *out = neg ? -value : value;
    return 1;
}

/**
 * Parse a hexadecimal integer without a prefix. Parsing stops at the first character that is not a
 * hexadecimal digit.
 *
 * @param text Text to parse.
 * @param out Receives the value.
 * @return 1 if one or more digits were found, else 0.
 */
int parse_hex(const char *text, int32_t *out) {
    int32_t value = 0;
    int any = 0;
    if (!text) {
        return 0;
    }
    while (*text) {
        char ch = *text++;
        int digit;
        if (ch >= '0' && ch <= '9') {
            digit = ch - '0';
        } else if (ch >= 'a' && ch <= 'f') {
            digit = ch - 'a' + 10;
        } else if (ch >= 'A' && ch <= 'F') {
            digit = ch - 'A' + 10;
        } else {
            break;
        }
        any = 1;
        value = (value << 4) | digit;
    }
    if (!any) {
        return 0;
    }
    *out = value;
    return 1;
}

/**
 * Copy a part of a string into a new, terminated buffer.
 *
 * @param text Start of the text.
 * @param length Number of characters to copy.
 * @return New buffer that the caller frees with free(), or NULL if there is no memory.
 */
static char *span_dup(const char *text, JsonLength length) {
    char *copy = (char *)malloc((size_t)length + 1);
    if (!copy) {
        return NULL;
    }
    memcpy(copy, text, (size_t)length);
    copy[length] = 0;
    return copy;
}

/**
 * Copy the value of a JSON string into a new buffer, without the quotes.
 *
 * @param value JSON value. It must be a string.
 * @return New buffer that the caller frees with free(), or NULL if the value is not a string.
 */
char *json_string_dup(const JsonSpan *value) {
    const char *text;
    JsonLength length;
    if (!json_unquote(value, &text, &length)) {
        return NULL;
    }
    return span_dup(text, length);
}

/**
 * Read a complete file into a new, terminated buffer. The file must not be larger than 16 MiB.
 *
 * @param path Path of the file.
 * @param length Receives the number of bytes read.
 * @return New buffer that the caller frees with free(), or NULL if the file cannot be read.
 */
char *read_all(const char *path, JsonLength *length) {
    char *data;
    size_t size;
#ifdef UMSKT_FREESTANDING
    void *file;
    uint32_t read = 0;
    uint32_t file_size;
    file = CreateFileA(path, UMSKT_GENERIC_READ, UMSKT_FILE_SHARE_READ, NULL, UMSKT_OPEN_EXISTING, UMSKT_FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == UMSKT_INVALID_HANDLE) {
        return NULL;
    }
    file_size = GetFileSize(file, NULL);
    if (file_size == UMSKT_INVALID_FILE_SIZE || file_size > 16 * 1024 * 1024) {
        CloseHandle(file);
        return NULL;
    }
    size = file_size;
    data = (char *)malloc(size + 1);
    if (!data) {
        CloseHandle(file);
        return NULL;
    }
    if (!ReadFile(file, data, (uint32_t)size, &read, NULL) || read != (uint32_t)size) {
        free(data);
        CloseHandle(file);
        return NULL;
    }
    CloseHandle(file);
#else
    FILE *file = fopen(path, "rb");
    long file_size;
    if (!file) {
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }
    file_size = ftell(file);
    if (file_size < 0 || file_size > 16L * 1024 * 1024 || (unsigned long)file_size >= (unsigned long)SIZE_MAX) {
        fclose(file);
        return NULL;
    }
    size = (size_t)file_size;
    if (fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    data = (char *)malloc(size + 1);
    if (!data) {
        fclose(file);
        return NULL;
    }
    if (fread(data, 1, size, file) != size) {
        free(data);
        fclose(file);
        return NULL;
    }
    fclose(file);
#endif
    data[size] = 0;
    *length = (JsonLength)size;
    return data;
}

/**
 * Copy the embedded keys.json into a new, terminated buffer.
 *
 * @param length Receives the number of bytes.
 * @return New buffer that the caller frees with free(), or NULL if there is no embedded file or no
 *        memory.
 */
char *read_embedded(JsonLength *length) {
    char *data;
    // A 16-bit target with a 16-bit size_t cannot hold the whole file.
    if (umskt_keys_json_size <= 0 || (unsigned long)umskt_keys_json_size >= (unsigned long)SIZE_MAX) {
        return NULL;
    }
    data = (char *)malloc((size_t)umskt_keys_json_size + 1);
    if (!data) {
        return NULL;
    }
    memcpy(data, umskt_keys_json, (size_t)umskt_keys_json_size);
    data[umskt_keys_json_size] = 0;
    *length = (JsonLength)umskt_keys_json_size;
    return data;
}

/**
 * Read one line from the standard input, without the line end.
 *
 * @param dst Destination buffer.
 * @param cap Size of the destination buffer, including the terminator.
 * @return 1 if a line was read, else 0.
 */
int read_stdin(char *dst, int cap) {
    int used = 0;
    if (cap < 2) {
        dst[0] = 0;
        return 0;
    }
#ifdef UMSKT_FREESTANDING
    void *input = GetStdHandle(UMSKT_STD_INPUT_HANDLE);
    if (input == NULL || input == UMSKT_INVALID_HANDLE) {
        dst[0] = 0;
        return 0;
    }
    while (used + 1 < cap) {
        char ch;
        uint32_t read = 0;
        if (!ReadFile(input, &ch, 1, &read, NULL) || read == 0) {
            break;
        }
        if (ch == '\n') {
            break;
        }
        if (ch != '\r') {
            dst[used++] = ch;
        }
    }
#else
    if (!fgets(dst, cap, stdin)) {
        dst[0] = 0;
        return 0;
    }
    used = (int)strlen(dst);
    while (used > 0 && (dst[used - 1] == '\n' || dst[used - 1] == '\r')) {
        dst[--used] = 0;
    }
    return 1;
#endif
    dst[used] = 0;
    return 1;
}
