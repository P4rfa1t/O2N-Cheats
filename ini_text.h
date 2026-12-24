#pragma once

#include <ctype.h>
#include <string.h>

static char *trim(char *text)
{
    while (*text && isspace((unsigned char)*text)) {
        ++text;
    }
    size_t n = strlen(text);
    while (n && isspace((unsigned char)text[n - 1])) {
        text[--n] = '\0';
    }
    return text;
}

static int label(char *out, size_t capacity, const char *value)
{
    size_t n = strlen(value);
    if (!n || n >= capacity || *out) {
        return 0;
    }
    /* Tesla's renderer expects valid UTF-8, including for SD-provided labels. */
    for (size_t i = 0; i < n;) {
        unsigned char first = (unsigned char)value[i++];
        if (first >= 0x20 && first < 0x7f) {
            continue;
        }
        unsigned count = first >= 0xf0 && first <= 0xf4 ? 3 :
                         first >= 0xe0 && first <= 0xef ? 2 :
                         first >= 0xc2 && first <= 0xdf ? 1 : 0;
        if (!count || count > n - i) {
            return 0;
        }
        unsigned char second = (unsigned char)value[i];
        if ((first == 0xe0 && second < 0xa0) || (first == 0xed && second >= 0xa0) ||
            (first == 0xf0 && second < 0x90) || (first == 0xf4 && second >= 0x90)) {
            return 0;
        }
        while (count--) {
            if (((unsigned char)value[i++] & 0xc0) != 0x80) {
                return 0;
            }
        }
    }
    memcpy(out, value, n + 1);
    return 1;
}
