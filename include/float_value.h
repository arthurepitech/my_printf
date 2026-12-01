/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** A double or long double split into sign, significand and exponent
*/

#ifndef FLOAT_VALUE_H_
    #define FLOAT_VALUE_H_

    #include <stdbool.h>
    #include <stdint.h>
    #include "spec.h"

typedef enum float_kind_e {
    FLOAT_FINITE,
    FLOAT_INFINITE,
    FLOAT_NAN
} float_kind_t;

/*
** A finite value is exactly significand * 2^exponent, where significand is
** the 128 bit integer high:low. fraction_bits is how %a splits it: the
** bits after the first hexadecimal digit (52 for double, 60 for the x87
** 80 bit long double, 112 for a 128 bit long double), as glibc prints.
*/
typedef struct float_value_s {
    bool negative;
    float_kind_t kind;
    uint64_t high;
    uint64_t low;
    int exponent;
    int fraction_bits;
} float_value_t;

void float_from_double(double number, float_value_t *value);
void float_from_long_double(long double number, float_value_t *value);
void float_fetch(args_t *args, const spec_t *spec, float_value_t *value);
bool float_is_zero(const float_value_t *value);

#endif /* !FLOAT_VALUE_H_ */
