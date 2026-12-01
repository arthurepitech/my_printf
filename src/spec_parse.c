/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Parses flags, width, precision, length and conversion
*/

#include <limits.h>
#include "spec.h"

static const char FLAG_CHARS[] = "-+ #0'I";
static const unsigned int FLAG_BITS[] = {
    FLAG_MINUS, FLAG_PLUS, FLAG_SPACE, FLAG_HASH, FLAG_ZERO, FLAG_GROUP,
    FLAG_I18N
};

static unsigned int flag_bit(char c)
{
    for (int i = 0; FLAG_CHARS[i] != '\0'; i++) {
        if (FLAG_CHARS[i] == c)
            return FLAG_BITS[i];
    }
    return 0;
}

/* Every digit is consumed, like glibc, even past INT_MAX. */
static const char *read_number(const char *cursor, int *value,
    bool *overflow)
{
    int digit = 0;

    *value = 0;
    *overflow = false;
    while (*cursor >= '0' && *cursor <= '9') {
        digit = *cursor - '0';
        if (*value > (INT_MAX - digit) / 10)
            *overflow = true;
        else
            *value = *value * 10 + digit;
        cursor++;
    }
    return cursor;
}

/*
** A negative '*' width means '-' and its magnitude, 2^31 for INT_MIN.
** FLAG_STAR_LEFT records that the '-' did not come from the flags. A digit
** right after '*' is not read: glibc takes it as the conversion letter.
*/
static const char *parse_width(const char *cursor, args_t *args,
    bool lenient, spec_t *spec)
{
    int value = 0;
    bool overflow = false;

    if (*cursor == '*') {
        value = args != NULL ? va_arg(*args->list, int) : 0;
        if (value < 0 && !(spec->flags & FLAG_MINUS))
            spec->flags |= FLAG_MINUS | FLAG_STAR_LEFT;
        spec->width = value < 0 ? 0u - (unsigned int)value
            : (unsigned int)value;
        return cursor + 1;
    }
    cursor = read_number(cursor, &value, &overflow);
    if (overflow && !lenient)
        spec->error = FAILURE_OVERFLOW;
    if (!overflow)
        spec->width = (size_t)value;
    return cursor;
}

/* A negative '*' precision counts as no precision at all. */
static const char *parse_precision(const char *cursor, args_t *args,
    bool lenient, spec_t *spec)
{
    int value = 0;
    bool overflow = false;

    if (*cursor != '.')
        return cursor;
    cursor++;
    if (*cursor == '*') {
        value = args != NULL ? va_arg(*args->list, int) : 0;
        spec->precision = value < 0 ? PRECISION_NONE : value;
        return cursor + 1;
    }
    cursor = read_number(cursor, &value, &overflow);
    spec->precision = overflow ? PRECISION_NONE : value;
    if (overflow && !lenient)
        spec->error = FAILURE_OVERFLOW;
    return cursor;
}

void spec_parse(const char *start, args_t *args, bool lenient, spec_t *spec)
{
    const char *cursor = start;

    spec->flags = 0;
    spec->width = 0;
    spec->precision = PRECISION_NONE;
    spec->length = LENGTH_NONE;
    spec->error = FAILURE_NONE;
    while (flag_bit(*cursor) != 0) {
        spec->flags |= flag_bit(*cursor);
        cursor++;
    }
    cursor = parse_width(cursor, args, lenient, spec);
    cursor = parse_precision(cursor, args, lenient, spec);
    cursor = spec_length(cursor, spec);
    spec->conversion = *cursor;
    spec->end = *cursor != '\0' ? cursor + 1 : cursor;
}
