/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** a A: hexadecimal significand and binary exponent, as glibc splits them
*/

#include "float_format.h"

#define HEX_DIGITS_MAX 28

/*
** The first hexadecimal digit, the fraction digits after it, and the
** binary exponent; count is the number of digits up to the last nonzero.
*/
typedef struct hex_float_s {
    int leading;
    int digits[HEX_DIGITS_MAX];
    int total;
    int count;
    int exponent;
} hex_float_t;

static int bits_at(const float_value_t *value, int shift)
{
    if (shift >= 64)
        return (int)(value->high >> (shift - 64) & 0xf);
    return (int)(value->low >> shift & 0xf);
}

static void split_hex(const float_value_t *value, hex_float_t *hex)
{
    hex->total = value->fraction_bits / 4;
    hex->leading = bits_at(value, value->fraction_bits);
    hex->exponent = value->exponent + value->fraction_bits;
    if (float_is_zero(value))
        hex->exponent = 0;
    hex->count = 0;
    for (int i = 0; i < hex->total; i++) {
        hex->digits[i] = bits_at(value, value->fraction_bits - 4 * (i + 1));
        if (hex->digits[i] != 0)
            hex->count = i + 1;
    }
}

/*
** Round to nearest, ties to even, on the dropped digits. A carry out of
** the leading digit 'f' gives a leading '1' and an exponent 4 higher.
*/
static void round_hex(hex_float_t *hex, int precision)
{
    int last = precision > 0 ? hex->digits[precision - 1] : hex->leading;
    int next = hex->digits[precision];
    bool more = (next & 7) != 0 || precision + 1 < hex->count;

    hex->count = precision;
    if (next < 8 || !((last & 1) || more))
        return;
    for (int i = precision - 1; i >= 0; i--) {
        hex->digits[i] = (hex->digits[i] + 1) & 0xf;
        if (hex->digits[i] != 0)
            return;
    }
    hex->leading++;
    if (hex->leading > 15) {
        hex->leading = 1;
        hex->exponent += 4;
    }
}

static void emit_hex_body(output_t *out, const spec_t *spec,
    const hex_float_t *hex, int precision)
{
    const char *alphabet = float_is_upper(spec) ? "0123456789ABCDEF"
        : "0123456789abcdef";
    char text[HEX_DIGITS_MAX + 16];
    size_t length = 0;
    int stored = precision < hex->total ? precision : hex->total;

    text[length++] = alphabet[hex->leading];
    if (precision > 0 || (spec->flags & FLAG_HASH))
        text[length++] = '.';
    for (int i = 0; i < stored; i++)
        text[length++] = alphabet[hex->digits[i]];
    output_bytes(out, text, length);
    output_repeat(out, '0', (size_t)(precision - stored));
    length = float_exponent(text, float_is_upper(spec) ? 'P' : 'p',
        hex->exponent, 1);
    output_bytes(out, text, length);
}

static size_t hex_length(const spec_t *spec, const hex_float_t *hex,
    int precision)
{
    char exponent[16];
    size_t length = 1 + (size_t)precision;

    if (precision > 0 || (spec->flags & FLAG_HASH))
        length++;
    return length + float_exponent(exponent, 'p', hex->exponent, 1);
}

/* Where glibc pads %f with zeros after the number, %a gets no padding. */
static void emit_hex(output_t *out, const spec_t *spec,
    const float_value_t *value, bool unpadded)
{
    hex_float_t hex;
    char prefix[3];
    field_t field = {prefix, 0, 0, false};
    int precision = 0;
    spec_t shown = *spec;

    if (unpadded)
        shown.width = 0;
    split_hex(value, &hex);
    precision = spec->precision < 0 ? hex.count : spec->precision;
    if (precision < hex.count)
        round_hex(&hex, precision);
    field.prefix_length = sign_prefix(spec, value->negative, prefix);
    prefix[field.prefix_length++] = '0';
    prefix[field.prefix_length++] = float_is_upper(spec) ? 'X' : 'x';
    field.length = field.prefix_length + hex_length(spec, &hex, precision);
    field.zero_fill = (spec->flags & FLAG_ZERO) && !(spec->flags & FLAG_MINUS);
    field_open(out, &shown, &field);
    emit_hex_body(out, spec, &hex, precision);
    field_close(out, &shown, field.length);
}

void convert_hex_float(printer_t *printer, const spec_t *spec)
{
    float_value_t value;

    float_fetch(&printer->args, spec, &value);
    if (value.kind == FLOAT_FINITE)
        emit_hex(&printer->out, spec, &value,
            float_zeros_after(printer, spec));
    else
        float_emit_special(&printer->out, spec, &value);
}
