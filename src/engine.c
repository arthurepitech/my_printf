/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Walks the format: copies the text, dispatches each specification
*/

#include "printer.h"

typedef struct conversion_s {
    const char *letters;
    converter_t convert;
} conversion_t;

/* The C99 conversions; bonus/ adds b, B, S and C through extension.c. */
static const conversion_t CONVERSIONS[] = {
    {"di", convert_signed}, {"uoxX", convert_unsigned}, {"c", convert_char},
    {"s", convert_string}, {"p", convert_pointer}, {"n", convert_count},
    {"%", convert_percent}, {"fFeEgG", convert_float},
    {"aA", convert_hex_float}, {NULL, NULL}
};

static converter_t find_converter(char letter)
{
    for (int i = 0; CONVERSIONS[i].letters != NULL && letter != '\0'; i++) {
        for (int j = 0; CONVERSIONS[i].letters[j] != '\0'; j++) {
            if (CONVERSIONS[i].letters[j] == letter)
                return CONVERSIONS[i].convert;
        }
    }
    return letter != '\0' ? extension_converter(letter) : NULL;
}

/*
** glibc parses everything left before printing in its second mode: an
** invalid wN modifier further on fails the call before this point.
*/
static bool rest_is_valid(const char *cursor)
{
    spec_t spec;

    while (*cursor != '\0') {
        if (*cursor != '%') {
            cursor++;
            continue;
        }
        spec_parse(cursor + 1, NULL, true, &spec);
        if (spec.error != FAILURE_NONE)
            return false;
        cursor = spec.end;
    }
    return true;
}

/*
** glibc's first parser hands some specifications to the second one: any
** unknown conversion, and 'h' before a conversion that is not an integer.
*/
static bool needs_second_mode(const spec_t *spec, converter_t convert)
{
    const char *letters = "cCsSpfFeEgGaA";

    if (convert == NULL)
        return true;
    if (spec->length != LENGTH_H)
        return false;
    for (int i = 0; letters[i] != '\0'; i++) {
        if (letters[i] == spec->conversion)
            return true;
    }
    return false;
}

/*
** In the first mode, an unfinished specification fails (EINVAL in glibc).
** In the second one it is printed back, like any unknown conversion.
*/
static void run_spec(printer_t *printer, const spec_t *spec,
    const char *percent)
{
    converter_t convert = find_converter(spec->conversion);
    failure_t error = spec->error;

    if (error == FAILURE_NONE && !printer->lenient
        && needs_second_mode(spec, convert)) {
        if (spec->conversion == '\0' || !rest_is_valid(percent))
            error = FAILURE_INVALID;
        printer->lenient = error == FAILURE_NONE;
    }
    if (error != FAILURE_NONE) {
        output_fail(&printer->out, error);
        return;
    }
    if (convert != NULL)
        convert(printer, spec);
    else
        convert_unknown(printer, spec);
}

static int run_format(printer_t *printer, const char *format)
{
    const char *cursor = format;
    size_t length = 0;
    spec_t spec;

    while (*cursor != '\0' && printer->out.error == FAILURE_NONE) {
        length = 0;
        while (cursor[length] != '\0' && cursor[length] != '%')
            length++;
        output_bytes(&printer->out, cursor, length);
        cursor += length;
        if (*cursor != '%')
            continue;
        spec_parse(cursor + 1, &printer->args, printer->lenient, &spec);
        run_spec(printer, &spec, cursor);
        cursor = spec.end;
    }
    return output_finish(&printer->out);
}

int printer_run(printer_t *printer, const char *format, va_list *args)
{
    if (format == NULL)
        return -1;
    printer->lenient = false;
    printer->args.list = args;
    return run_format(printer, format);
}
