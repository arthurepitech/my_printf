/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Length modifiers, including the C23 wN and wfN bit widths
*/

#include <errno.h>
#include <stdint.h>
#include "spec.h"

typedef struct length_name_s {
    const char *text;
    length_t length;
} length_name_t;

static const length_name_t LENGTH_NAMES[] = {
    {"hh", LENGTH_HH}, {"h", LENGTH_H}, {"ll", LENGTH_LL}, {"l", LENGTH_L},
    {"L", LENGTH_LL}, {"q", LENGTH_LL}, {"j", LENGTH_J}, {"z", LENGTH_Z},
    {"Z", LENGTH_Z}, {"t", LENGTH_T}, {NULL, LENGTH_NONE}
};

static const size_t LENGTH_SIZES[] = {
    sizeof(int), sizeof(char), sizeof(short), sizeof(long),
    sizeof(long long), sizeof(intmax_t), sizeof(size_t), sizeof(ptrdiff_t),
    sizeof(int8_t), sizeof(int16_t), sizeof(int32_t), sizeof(int64_t),
    sizeof(int_fast8_t), sizeof(int_fast16_t), sizeof(int_fast32_t),
    sizeof(int_fast64_t)
};

static bool starts_with(const char *cursor, const char *prefix)
{
    for (int i = 0; prefix[i] != '\0'; i++) {
        if (cursor[i] != prefix[i])
            return false;
    }
    return true;
}

/* "w" then optional "f" then 8, 16, 32 or 64; anything else is EINVAL. */
static const char *parse_bit_width(const char *cursor, spec_t *spec)
{
    bool fast = cursor[1] == 'f';
    int bits = 0;

    cursor += fast ? 2 : 1;
    while (*cursor >= '0' && *cursor <= '9') {
        if (bits <= 64)
            bits = bits * 10 + (*cursor - '0');
        cursor++;
    }
    if (bits != 8 && bits != 16 && bits != 32 && bits != 64) {
        spec->error = EINVAL;
        return cursor;
    }
    spec->length = (fast ? LENGTH_WF8 : LENGTH_W8) + (bits == 16)
        + 2 * (bits == 32) + 3 * (bits == 64);
    return cursor;
}

/* Only one modifier is taken: in "%hld", 'l' is the conversion. */
const char *spec_length(const char *cursor, spec_t *spec)
{
    if (*cursor == 'w')
        return parse_bit_width(cursor, spec);
    for (int i = 0; LENGTH_NAMES[i].text != NULL; i++) {
        if (starts_with(cursor, LENGTH_NAMES[i].text)) {
            spec->length = LENGTH_NAMES[i].length;
            return cursor + (LENGTH_NAMES[i].text[1] != '\0' ? 2 : 1);
        }
    }
    return cursor;
}

/*
** glibc's view of the modifiers: c and s turn wide as soon as the type is
** longer than int (l, ll, and j, z, t, wN by size); floating conversions
** read a long double when it is longer than long (ll, L, q).
*/
bool spec_is_wide(const spec_t *spec)
{
    if (spec->length == LENGTH_L || spec->length == LENGTH_LL)
        return true;
    if (spec->length == LENGTH_HH || spec->length == LENGTH_H)
        return false;
    return LENGTH_SIZES[spec->length] > sizeof(int);
}

bool spec_is_long_double(const spec_t *spec)
{
    if (spec->length == LENGTH_LL)
        return true;
    if (spec->length <= LENGTH_L)
        return false;
    return LENGTH_SIZES[spec->length] > sizeof(long);
}
