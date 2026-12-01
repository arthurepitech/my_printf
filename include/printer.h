/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** The formatting engine and the conversions it dispatches to
*/

#ifndef PRINTER_H_
    #define PRINTER_H_

    #include <stdbool.h>
    #include <stdint.h>
    #include "output.h"
    #include "spec.h"

/*
** lenient turns on at the first unknown conversion: glibc then re-reads
** the rest of the format with its second parser, which prints a dangling
** '%' back and ignores oversized widths instead of failing.
*/
typedef struct printer_s {
    output_t out;
    args_t args;
    bool lenient;
} printer_t;

typedef void (*converter_t)(printer_t *printer, const spec_t *spec);

/*
** Formats into printer->out, which the caller has set up. The arguments
** come through a pointer to the caller's va_list: no va_copy needed.
*/
int printer_run(printer_t *printer, const char *format, va_list *args);

/* The conversions bonus/ adds (b B S C); none in the core library. */
converter_t extension_converter(char letter);

/*
** A field: spaces, prefix (sign, 0x), zero padding, body, spaces.
** unpadded ignores the width: glibc's quirks for %a and the 'I' flag.
*/
typedef struct field_s {
    const char *prefix;
    size_t prefix_length;
    size_t length;
    bool zero_fill;
    bool unpadded;
} field_t;

void field_open(output_t *out, const spec_t *spec, const field_t *field);
void field_close(output_t *out, const spec_t *spec, const field_t *field);
void field_text(output_t *out, const spec_t *spec, const char *text,
    size_t length);
size_t sign_prefix(const spec_t *spec, bool negative, char *prefix);
const char *null_string(const spec_t *spec);

typedef struct integer_s {
    uintmax_t magnitude;
    bool negative;
    bool signed_style;
} integer_t;

/*
** How a magnitude is written: its base and digits, the prefix '#' adds to a
** nonzero value (forced for %p), and the leading 0 of octal.
*/
typedef struct radix_s {
    unsigned int base;
    const char *digits;
    const char *prefix;
    bool octal_zero;
    bool forced;
} radix_t;

intmax_t fetch_signed(args_t *args, length_t length);
uintmax_t fetch_unsigned(args_t *args, length_t length);
void emit_integer(output_t *out, const spec_t *spec, const integer_t *number,
    const radix_t *radix);

void convert_signed(printer_t *printer, const spec_t *spec);
void convert_unsigned(printer_t *printer, const spec_t *spec);
void convert_pointer(printer_t *printer, const spec_t *spec);
void convert_count(printer_t *printer, const spec_t *spec);
void convert_char(printer_t *printer, const spec_t *spec);
void convert_string(printer_t *printer, const spec_t *spec);
void convert_wide_char(printer_t *printer, const spec_t *spec);
void convert_wide_string(printer_t *printer, const spec_t *spec);
void convert_percent(printer_t *printer, const spec_t *spec);
void convert_unknown(printer_t *printer, const spec_t *spec);
void convert_float(printer_t *printer, const spec_t *spec);
void convert_hex_float(printer_t *printer, const spec_t *spec);

#endif /* !PRINTER_H_ */
