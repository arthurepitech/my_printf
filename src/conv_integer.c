/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** d i u o x X b B: digits, precision, sign and prefix
*/

#include <stdint.h>
#include "printer.h"

#define INTEGER_DIGITS (sizeof(uintmax_t) * 8)

static unsigned int base_of(char conversion)
{
    if (conversion == 'o')
        return 8;
    if (conversion == 'x' || conversion == 'X')
        return 16;
    if (conversion == 'b' || conversion == 'B')
        return 2;
    return 10;
}

/* Writes the digits backwards, ending at end; returns how many. */
static size_t render_digits(uintmax_t value, char conversion, char *end)
{
    const char *digits = "0123456789abcdef";
    unsigned int base = base_of(conversion);
    size_t count = 0;

    if (conversion == 'X')
        digits = "0123456789ABCDEF";
    do {
        count++;
        end[-(ptrdiff_t)count] = digits[value % base];
        value /= base;
    } while (value != 0);
    return count;
}

/* '#' with o raises the precision just enough to start with a zero. */
static size_t precision_zeros(const spec_t *spec, char conversion,
    const char *first, size_t count)
{
    size_t zeros = 0;

    if (spec->precision > 0 && (size_t)spec->precision > count)
        zeros = (size_t)spec->precision - count;
    if (conversion == 'o' && (spec->flags & FLAG_HASH) && zeros == 0
        && (count == 0 || *first != '0'))
        zeros = 1;
    return zeros;
}

/* Sign for d, i and p only; 0x, 0X, 0b, 0B for nonzero values with '#'. */
static size_t integer_prefix(const spec_t *spec, const integer_t *number,
    char conversion, char *prefix)
{
    size_t length = 0;
    bool radix = conversion == 'x' || conversion == 'X'
        || conversion == 'b' || conversion == 'B';

    if (number->negative || number->signed_style)
        length = sign_prefix(spec, number->negative, prefix);
    if ((spec->flags & FLAG_HASH) && radix && number->magnitude != 0) {
        prefix[length] = '0';
        prefix[length + 1] = conversion;
        length += 2;
    }
    return length;
}

/* Precision 0 prints no digit for 0; a precision disables the '0' flag. */
void emit_integer(output_t *out, const spec_t *spec, const integer_t *number,
    char conversion)
{
    char digits[INTEGER_DIGITS];
    char prefix[3];
    char *end = digits + INTEGER_DIGITS;
    size_t count = 0;
    size_t zeros = 0;
    field_t field = {prefix, 0, 0, false};

    if (number->magnitude != 0 || spec->precision != 0)
        count = render_digits(number->magnitude, conversion, end);
    zeros = precision_zeros(spec, conversion, end - count, count);
    field.prefix_length = integer_prefix(spec, number, conversion, prefix);
    field.length = field.prefix_length + zeros + count;
    field.zero_fill = (spec->flags & FLAG_ZERO)
        && !(spec->flags & FLAG_MINUS) && spec->precision < 0;
    field_open(out, spec, &field);
    output_repeat(out, '0', zeros);
    output_bytes(out, end - count, count);
    field_close(out, spec, field.length);
}

void convert_signed(printer_t *printer, const spec_t *spec)
{
    intmax_t value = fetch_signed(&printer->args, spec->length);
    integer_t number = {(uintmax_t)value, value < 0, true};

    if (value < 0)
        number.magnitude = 0 - (uintmax_t)value;
    emit_integer(&printer->out, spec, &number, spec->conversion);
}

void convert_unsigned(printer_t *printer, const spec_t *spec)
{
    integer_t number = {0, false, false};

    number.magnitude = fetch_unsigned(&printer->args, spec->length);
    emit_integer(&printer->out, spec, &number, spec->conversion);
}
