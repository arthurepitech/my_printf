/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Walks the format: copies the text, dispatches each specification
*/

#include <errno.h>
#include "printer.h"

typedef struct conversion_s {
    const char *letters;
    converter_t convert;
} conversion_t;

static const conversion_t CONVERSIONS[] = {
    {"di", convert_signed}, {"uoxXbB", convert_unsigned},
    {"cC", convert_char}, {"sS", convert_string}, {"p", convert_pointer},
    {"n", convert_count}, {"%", convert_percent},
    {"fFeEgG", convert_float}, {"aA", convert_hex_float}, {NULL, NULL}
};

static converter_t find_converter(char letter)
{
    for (int i = 0; CONVERSIONS[i].letters != NULL && letter != '\0'; i++) {
        for (int j = 0; CONVERSIONS[i].letters[j] != '\0'; j++) {
            if (CONVERSIONS[i].letters[j] == letter)
                return CONVERSIONS[i].convert;
        }
    }
    return NULL;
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
        if (spec.error != 0)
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
** In the first mode, an unfinished specification fails with EINVAL. In
** the second one it is printed back, like any unknown conversion.
*/
static void run_spec(printer_t *printer, const spec_t *spec,
    const char *percent)
{
    converter_t convert = find_converter(spec->conversion);
    int error = spec->error;

    if (error == 0 && !printer->lenient && needs_second_mode(spec, convert)) {
        if (spec->conversion == '\0' || !rest_is_valid(percent))
            error = EINVAL;
        printer->lenient = error == 0;
    }
    if (error != 0) {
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

    while (*cursor != '\0' && printer->out.error == 0) {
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

int printer_run(printer_t *printer, const char *format, va_list args)
{
    int result = 0;

    if (format == NULL) {
        errno = EINVAL;
        return -1;
    }
    printer->lenient = false;
    va_copy(printer->args.list, args);
    result = run_format(printer, format);
    va_end(printer->args.list);
    return result;
}
