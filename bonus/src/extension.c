/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Bonus conversions, with glibc's meaning: %b and %B print in binary (C23),
** %S and %C are %ls and %lc. The subject's %S, which prints non printable
** characters in octal, would have nothing to be compared with.
*/

#include "printer.h"

static const radix_t BINARY_LOWER = {2, "01", "0b", false, false};
static const radix_t BINARY_UPPER = {2, "01", "0B", false, false};

static void convert_binary(printer_t *printer, const spec_t *spec)
{
    integer_t number = {0, false, false};

    number.magnitude = fetch_unsigned(&printer->args, spec->length);
    emit_integer(&printer->out, spec, &number,
        spec->conversion == 'B' ? &BINARY_UPPER : &BINARY_LOWER);
}

converter_t extension_converter(char letter)
{
    if (letter == 'b' || letter == 'B')
        return convert_binary;
    if (letter == 'S')
        return convert_wide_string;
    if (letter == 'C')
        return convert_wide_char;
    return NULL;
}
