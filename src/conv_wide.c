/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** lc and ls: wide characters converted in the C locale
*/

#include <wchar.h>
#include "printer.h"

/*
** In the C locale, glibc converts a wide character to one byte when it is
** ASCII and fails otherwise (EILSEQ in glibc): the call returns -1. The cast
** to unsigned long also turns a negative (signed) wchar_t into a refusal.
*/
static bool is_ascii(unsigned long c)
{
    return c <= 0x7f;
}

void convert_wide_char(printer_t *printer, const spec_t *spec)
{
    wint_t c = va_arg(*printer->args.list, wint_t);
    char byte = (char)c;

    if (!is_ascii((unsigned long)c)) {
        output_fail(&printer->out, FAILURE_ENCODING);
        return;
    }
    field_text(&printer->out, spec, &byte, 1);
}

/* Bytes to print, or -1 when a character inside the precision is not ASCII. */
static long wide_length(const wchar_t *text, int precision)
{
    long length = 0;

    while ((precision < 0 || length < precision) && text[length] != 0) {
        if (!is_ascii((unsigned long)text[length]))
            return -1;
        length++;
    }
    return length;
}

static void emit_wide(output_t *out, const spec_t *spec,
    const wchar_t *text, size_t length)
{
    field_t field = {"", 0, length, false, false};
    char byte = 0;

    field_open(out, spec, &field);
    for (size_t i = 0; i < length; i++) {
        byte = (char)text[i];
        output_bytes(out, &byte, 1);
    }
    field_close(out, spec, &field);
}

void convert_wide_string(printer_t *printer, const spec_t *spec)
{
    const wchar_t *text = va_arg(*printer->args.list, const wchar_t *);
    const char *null_text = NULL;
    long length = 0;

    if (text == NULL) {
        null_text = null_string(spec);
        field_text(&printer->out, spec, null_text, null_text[0] ? 6 : 0);
        return;
    }
    length = wide_length(text, spec->precision);
    if (length < 0) {
        output_fail(&printer->out, FAILURE_ENCODING);
        return;
    }
    emit_wide(&printer->out, spec, text, (size_t)length);
}
