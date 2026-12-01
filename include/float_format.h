/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Shared pieces of the floating point conversions
*/

#ifndef FLOAT_FORMAT_H_
    #define FLOAT_FORMAT_H_

    #include "bigdec.h"
    #include "float_value.h"
    #include "printer.h"

/*
** The digits written, from position top down to bottom, a point after
** position point_after when point is set, and an exponent for e style.
** hide_digits reproduces glibc's 'I' flag in the C locale, where every
** digit of f, e and g output (and their zero padding) comes out empty.
*/
typedef struct layout_s {
    int top;
    int bottom;
    int point_after;
    bool point;
    bool has_exponent;
    int exponent;
    bool hide_digits;
} layout_t;

void float_emit_digits(output_t *out, const spec_t *spec,
    const bigdec_t *number, const layout_t *layout);
size_t float_exponent(char *text, char letter, int exponent,
    size_t min_digits);
void float_emit_special(output_t *out, const spec_t *spec,
    const float_value_t *value);
bool float_is_upper(const spec_t *spec);
bool float_zeros_after(const printer_t *printer, const spec_t *spec);

#endif /* !FLOAT_FORMAT_H_ */
