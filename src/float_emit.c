/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Writes digits, exponents, infinities and NaNs
*/

#include "float_format.h"

bool float_is_upper(const spec_t *spec)
{
    return spec->conversion >= 'A' && spec->conversion <= 'Z';
}

/* "e+05", "e-308", "p+0": letter, sign, at least min_digits (1 or 2). */
size_t float_exponent(char *text, char letter, int exponent,
    size_t min_digits)
{
    char digits[12];
    size_t count = 0;
    size_t length = 0;
    unsigned int magnitude = exponent < 0 ? 0u - (unsigned int)exponent
        : (unsigned int)exponent;

    text[length++] = letter;
    text[length++] = exponent < 0 ? '-' : '+';
    do {
        digits[count++] = (char)('0' + magnitude % 10);
        magnitude /= 10;
    } while (magnitude != 0);
    if (count < min_digits)
        digits[count++] = '0';
    while (count > 0)
        text[length++] = digits[--count];
    return length;
}

static void flush_chunk(output_t *out, char *chunk, size_t used,
    bool hide_digits)
{
    size_t kept = 0;

    for (size_t i = 0; i < used && hide_digits; i++) {
        if (chunk[i] < '0' || chunk[i] > '9')
            chunk[kept++] = chunk[i];
    }
    output_bytes(out, chunk, hide_digits ? kept : used);
}

/* Digits go out in chunks; the point follows position point_after. */
void float_emit_digits(output_t *out, const spec_t *spec,
    const bigdec_t *number, const layout_t *layout)
{
    char chunk[80];
    size_t used = 0;

    for (int position = layout->top; position >= layout->bottom;
        position--) {
        chunk[used++] = (char)('0' + bigdec_digit(number, position));
        if (layout->point && position == layout->point_after)
            chunk[used++] = '.';
        if (used >= 64) {
            flush_chunk(out, chunk, used, layout->hide_digits);
            used = 0;
        }
    }
    if (layout->has_exponent)
        used += float_exponent(chunk + used,
            float_is_upper(spec) ? 'E' : 'e', layout->exponent, 2);
    flush_chunk(out, chunk, used, layout->hide_digits);
}

/* inf and nan keep their sign and flags but are padded with spaces. */
void float_emit_special(output_t *out, const spec_t *spec,
    const float_value_t *value)
{
    const char *word = value->kind == FLOAT_NAN ? "nan" : "inf";
    char text[4];
    size_t length = sign_prefix(spec, value->negative, text);
    field_t field = {"", 0, length + 3, false, false};

    for (int i = 0; i < 3; i++) {
        text[length] = float_is_upper(spec) ? (char)(word[i] - 32) : word[i];
        length++;
    }
    field_open(out, spec, &field);
    output_bytes(out, text, length);
    field_close(out, spec, &field);
}
