/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** d i u o x X: digits, precision, sign and prefix
*/

#include <stdint.h>
#include "printer.h"

#define INTEGER_DIGITS (sizeof(uintmax_t) * 8)

static const radix_t DECIMAL = {10, "0123456789", "", false, false};
static const radix_t OCTAL = {8, "01234567", "", true, false};
static const radix_t HEX_LOWER = {16, "0123456789abcdef", "0x", false, false};
static const radix_t HEX_UPPER = {16, "0123456789ABCDEF", "0X", false, false};

static const radix_t *radix_of(char conversion)
{
    if (conversion == 'o')
        return &OCTAL;
    if (conversion == 'x')
        return &HEX_LOWER;
    if (conversion == 'X')
        return &HEX_UPPER;
    return &DECIMAL;
}

/* Writes the digits backwards, ending at end; returns how many. */
static size_t render_digits(uintmax_t value, const radix_t *radix, char *end)
{
    size_t count = 0;

    do {
        count++;
        end[-(ptrdiff_t)count] = radix->digits[value % radix->base];
        value /= radix->base;
    } while (value != 0);
    return count;
}

/* '#' with o raises the precision just enough to start with a zero. */
static size_t precision_zeros(const spec_t *spec, const radix_t *radix,
    const char *first, size_t count)
{
    size_t zeros = 0;

    if (spec->precision > 0 && (size_t)spec->precision > count)
        zeros = (size_t)spec->precision - count;
    if (radix->octal_zero && (spec->flags & FLAG_HASH) && zeros == 0
        && (count == 0 || *first != '0'))
        zeros = 1;
    return zeros;
}

/* The sign (d, i, p), then 0x or 0X for a nonzero value with '#' (or %p). */
static size_t integer_prefix(const spec_t *spec, const integer_t *number,
    const radix_t *radix, char *prefix)
{
    size_t length = 0;
    bool shown = (spec->flags & FLAG_HASH) || radix->forced;

    if (number->negative || number->signed_style)
        length = sign_prefix(spec, number->negative, prefix);
    if (shown && radix->prefix[0] != '\0' && number->magnitude != 0) {
        prefix[length] = radix->prefix[0];
        prefix[length + 1] = radix->prefix[1];
        length += 2;
    }
    return length;
}

/* Precision 0 prints no digit for 0; a precision disables the '0' flag. */
void emit_integer(output_t *out, const spec_t *spec, const integer_t *number,
    const radix_t *radix)
{
    char digits[INTEGER_DIGITS];
    char prefix[3];
    char *end = digits + INTEGER_DIGITS;
    size_t count = 0;
    size_t zeros = 0;
    field_t field = {prefix, 0, 0, false, false};

    if (number->magnitude != 0 || spec->precision != 0)
        count = render_digits(number->magnitude, radix, end);
    zeros = precision_zeros(spec, radix, end - count, count);
    field.prefix_length = integer_prefix(spec, number, radix, prefix);
    field.length = field.prefix_length + zeros + count;
    field.zero_fill = (spec->flags & FLAG_ZERO)
        && !(spec->flags & FLAG_MINUS) && spec->precision < 0;
    field_open(out, spec, &field);
    output_repeat(out, '0', zeros);
    output_bytes(out, end - count, count);
    field_close(out, spec, &field);
}

void convert_signed(printer_t *printer, const spec_t *spec)
{
    intmax_t value = fetch_signed(&printer->args, spec->length);
    integer_t number = {(uintmax_t)value, value < 0, true};

    if (value < 0)
        number.magnitude = 0 - (uintmax_t)value;
    emit_integer(&printer->out, spec, &number, &DECIMAL);
}

void convert_unsigned(printer_t *printer, const spec_t *spec)
{
    integer_t number = {0, false, false};

    number.magnitude = fetch_unsigned(&printer->args, spec->length);
    emit_integer(&printer->out, spec, &number, radix_of(spec->conversion));
}
