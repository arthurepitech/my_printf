/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Width and justification, shared by every conversion
*/

#include "printer.h"

/* Zero fill puts the padding between the prefix and the body. */
void field_open(output_t *out, const spec_t *spec, const field_t *field)
{
    size_t padding = 0;

    if (spec->width > field->length)
        padding = spec->width - field->length;
    if ((spec->flags & FLAG_MINUS) || field->unpadded)
        padding = 0;
    if (!field->zero_fill)
        output_repeat(out, ' ', padding);
    output_bytes(out, field->prefix, field->prefix_length);
    if (field->zero_fill)
        output_repeat(out, '0', padding);
}

void field_close(output_t *out, const spec_t *spec, const field_t *field)
{
    if ((spec->flags & FLAG_MINUS) && !field->unpadded
        && spec->width > field->length)
        output_repeat(out, ' ', spec->width - field->length);
}

/* Text is always padded with spaces, even with the '0' flag. */
void field_text(output_t *out, const spec_t *spec, const char *text,
    size_t length)
{
    field_t field = {"", 0, length, false, false};

    field_open(out, spec, &field);
    output_bytes(out, text, length);
    field_close(out, spec, &field);
}

/* '-' for negative values, else '+' or ' ' when those flags ask for it. */
size_t sign_prefix(const spec_t *spec, bool negative, char *prefix)
{
    if (negative)
        prefix[0] = '-';
    else if (spec->flags & FLAG_PLUS)
        prefix[0] = '+';
    else if (spec->flags & FLAG_SPACE)
        prefix[0] = ' ';
    else
        return 0;
    return 1;
}
