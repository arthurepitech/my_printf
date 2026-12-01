/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** c, s and %: bytes copied as they are
*/

#include "printer.h"

void convert_char(printer_t *printer, const spec_t *spec)
{
    char c = 0;

    if (spec->conversion == 'C' || spec_is_wide(spec)) {
        convert_wide_char(printer, spec);
        return;
    }
    c = (char)(unsigned char)va_arg(printer->args.list, int);
    field_text(&printer->out, spec, &c, 1);
}

/* glibc prints "(null)" for a null string, or nothing below 6 bytes. */
const char *null_string(const spec_t *spec)
{
    if (spec->precision != PRECISION_NONE && spec->precision < 6)
        return "";
    return "(null)";
}

/* Never reads past the precision: the array may have no terminator. */
static size_t bounded_length(const char *text, int precision)
{
    size_t length = 0;

    while ((precision < 0 || length < (size_t)precision)
        && text[length] != '\0')
        length++;
    return length;
}

void convert_string(printer_t *printer, const spec_t *spec)
{
    const char *text = NULL;

    if (spec->conversion == 'S' || spec_is_wide(spec)) {
        convert_wide_string(printer, spec);
        return;
    }
    text = va_arg(printer->args.list, const char *);
    if (text == NULL)
        text = null_string(spec);
    field_text(&printer->out, spec, text,
        bounded_length(text, spec->precision));
}

/* "%%" ignores flags, width and precision. */
void convert_percent(printer_t *printer, const spec_t *spec)
{
    (void)spec;
    output_bytes(&printer->out, "%", 1);
}
