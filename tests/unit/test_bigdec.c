/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Unit tests of the exact decimal expansion
*/

#include <float.h>
#include "bigdec.h"
#include "helpers.h"

static void expand(double number, bigdec_t *digits)
{
    float_value_t value;

    float_from_double(number, &value);
    bigdec_init(digits, &value);
}

/* Digits from position top down to bottom, as text. */
static void read_digits(const bigdec_t *digits, int top, int bottom,
    char *text)
{
    for (int position = top; position >= bottom; position--)
        *text++ = (char)('0' + bigdec_digit(digits, position));
    *text = '\0';
}

Test(bigdec, expands_a_tenth_exactly)
{
    bigdec_t digits;
    char text[64];

    expand(0.1, &digits);
    cr_assert_eq(bigdec_top(&digits), -1);
    read_digits(&digits, -1, -55, text);
    cr_assert_str_eq(text,
        "1000000000000000055511151231257827021181583404541015625");
    cr_assert_eq(bigdec_digit(&digits, -56), 0);
}

Test(bigdec, expands_large_integers)
{
    bigdec_t digits;
    char text[32];

    expand(1e22, &digits);
    cr_assert_eq(bigdec_top(&digits), 22);
    read_digits(&digits, 22, 0, text);
    cr_assert_str_eq(text, "10000000000000000000000");
    expand(DBL_MAX, &digits);
    cr_assert_eq(bigdec_top(&digits), 308);
}

Test(bigdec, expands_the_smallest_subnormal)
{
    bigdec_t digits;
    char text[16];

    expand(4.9406564584124654e-324, &digits);
    cr_assert_eq(bigdec_top(&digits), -324);
    read_digits(&digits, -324, -333, text);
    cr_assert_str_eq(text, "4940656458");
    cr_assert_eq(bigdec_digit(&digits, -1074), 5);
    cr_assert_eq(bigdec_digit(&digits, -1075), 0);
}

Test(bigdec, zero_has_top_zero)
{
    bigdec_t digits;

    expand(0.0, &digits);
    cr_assert(bigdec_is_zero(&digits));
    cr_assert_eq(bigdec_top(&digits), 0);
}

Test(bigdec, rounds_half_to_even)
{
    bigdec_t digits;

    expand(2.5, &digits);
    bigdec_round(&digits, 0);
    cr_assert_eq(bigdec_digit(&digits, 0), 2);
    expand(3.5, &digits);
    bigdec_round(&digits, 0);
    cr_assert_eq(bigdec_digit(&digits, 0), 4);
    expand(0.125, &digits);
    bigdec_round(&digits, -2);
    cr_assert_eq(bigdec_digit(&digits, -2), 2);
}

Test(bigdec, rounds_above_half_up)
{
    bigdec_t digits;

    expand(0.35, &digits);
    bigdec_round(&digits, -1);
    cr_assert_eq(bigdec_digit(&digits, -1), 3);
    expand(2.5000001, &digits);
    bigdec_round(&digits, 0);
    cr_assert_eq(bigdec_digit(&digits, 0), 3);
}

Test(bigdec, carries_into_a_new_group)
{
    bigdec_t digits;

    expand(999999999.5, &digits);
    bigdec_round(&digits, 0);
    cr_assert_eq(bigdec_top(&digits), 9);
    cr_assert_eq(bigdec_digit(&digits, 9), 1);
    cr_assert_eq(bigdec_digit(&digits, 0), 0);
    cr_assert_eq(bigdec_digit(&digits, -1), 0);
}

Test(bigdec, expands_long_double_extremes)
{
    bigdec_t digits;
    float_value_t value;

    float_from_long_double(LDBL_MAX, &value);
    bigdec_init(&digits, &value);
    cr_assert_eq(bigdec_top(&digits), LDBL_MAX_10_EXP);
    float_from_long_double(LDBL_TRUE_MIN, &value);
    bigdec_init(&digits, &value);
#if LDBL_MANT_DIG == 64
    cr_assert_eq(bigdec_top(&digits), -4951);
#elif LDBL_MANT_DIG == 113
    cr_assert_eq(bigdec_top(&digits), -4966);
#else
    cr_assert_eq(bigdec_top(&digits), -324);
#endif
}
