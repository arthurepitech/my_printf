/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Unit tests of the floating point decoder
*/

#include <float.h>
#include <math.h>
#include "float_value.h"
#include "helpers.h"

Test(float_value, splits_a_double)
{
    float_value_t value;

    float_from_double(-1.5, &value);
    cr_assert(value.negative);
    cr_assert_eq(value.kind, FLOAT_FINITE);
    cr_assert_eq(value.low, 3ULL << 51);
    cr_assert_eq(value.exponent, -52);
    cr_assert_eq(value.fraction_bits, 52);
}

Test(float_value, splits_a_subnormal)
{
    float_value_t value;

    float_from_double(4.9406564584124654e-324, &value);
    cr_assert_eq(value.low, 1);
    cr_assert_eq(value.exponent, -1074);
}

Test(float_value, classifies_specials)
{
    float_value_t value;

    float_from_double(INFINITY, &value);
    cr_assert_eq(value.kind, FLOAT_INFINITE);
    float_from_double(-NAN, &value);
    cr_assert_eq(value.kind, FLOAT_NAN);
    cr_assert(value.negative);
    float_from_long_double(-INFINITY, &value);
    cr_assert_eq(value.kind, FLOAT_INFINITE);
    cr_assert(value.negative);
}

Test(float_value, splits_a_long_double)
{
    float_value_t value;

    float_from_long_double(1.0L, &value);
    cr_assert_not(value.negative);
    cr_assert(value.exponent + LDBL_MANT_DIG - 1 == 0);
    cr_assert(float_is_zero(&value) == false);
    float_from_long_double(0.0L, &value);
    cr_assert(float_is_zero(&value));
}
