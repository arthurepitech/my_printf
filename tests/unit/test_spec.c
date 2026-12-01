/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Unit tests of the specification parser
*/

#include <limits.h>
#include "helpers.h"
#include "spec.h"

static void parse(const char *text, spec_t *spec)
{
    spec_parse(text, NULL, false, spec);
}

static void parse_with_args(spec_t *spec, const char *text, ...)
{
    va_list list;
    args_t args = {&list};

    va_start(list, text);
    spec_parse(text, &args, false, spec);
    va_end(list);
}

Test(spec, reads_every_part)
{
    spec_t spec;

    parse("-+ #0'I12.5lld|", &spec);
    cr_assert_eq(spec.flags, FLAG_MINUS | FLAG_PLUS | FLAG_SPACE | FLAG_HASH
        | FLAG_ZERO | FLAG_GROUP | FLAG_I18N);
    cr_assert_eq(spec.width, 12);
    cr_assert_eq(spec.precision, 5);
    cr_assert_eq(spec.length, LENGTH_LL);
    cr_assert_eq(spec.conversion, 'd');
    cr_assert_eq(*spec.end, '|');
}

Test(spec, has_defaults)
{
    spec_t spec;

    parse("x", &spec);
    cr_assert_eq(spec.flags, 0);
    cr_assert_eq(spec.width, 0);
    cr_assert_eq(spec.precision, PRECISION_NONE);
    cr_assert_eq(spec.length, LENGTH_NONE);
}

Test(spec, point_alone_is_precision_zero)
{
    spec_t spec;

    parse(".f", &spec);
    cr_assert_eq(spec.precision, 0);
}

Test(spec, negative_star_width_left_justifies)
{
    spec_t spec;

    parse_with_args(&spec, "*d", -7);
    cr_assert_eq(spec.width, 7);
    cr_assert(spec.flags & FLAG_MINUS);
    parse_with_args(&spec, "*d", INT_MIN);
    cr_assert_eq(spec.width, 2147483648u);
}

Test(spec, negative_star_precision_is_none)
{
    spec_t spec;

    parse_with_args(&spec, ".*d", -3);
    cr_assert_eq(spec.precision, PRECISION_NONE);
}

Test(spec, digit_after_star_is_the_conversion)
{
    spec_t spec;

    parse_with_args(&spec, "*5d", 3);
    cr_assert_eq(spec.width, 3);
    cr_assert_eq(spec.conversion, '5');
}

Test(spec, width_past_int_max_overflows)
{
    spec_t spec;

    parse("2147483648d", &spec);
    cr_assert_eq(spec.error, FAILURE_OVERFLOW);
    parse(".99999999999d", &spec);
    cr_assert_eq(spec.error, FAILURE_OVERFLOW);
    spec_parse("2147483648d", NULL, true, &spec);
    cr_assert_eq(spec.error, FAILURE_NONE);
    cr_assert_eq(spec.width, 0);
}

Test(spec, reads_one_length_modifier)
{
    spec_t spec;

    parse("hld", &spec);
    cr_assert_eq(spec.length, LENGTH_H);
    cr_assert_eq(spec.conversion, 'l');
    parse("qd", &spec);
    cr_assert_eq(spec.length, LENGTH_LL);
    parse("Zu", &spec);
    cr_assert_eq(spec.length, LENGTH_Z);
}

Test(spec, reads_c23_bit_widths)
{
    spec_t spec;

    parse("w8d", &spec);
    cr_assert_eq(spec.length, LENGTH_W8);
    parse("wf64d", &spec);
    cr_assert_eq(spec.length, LENGTH_WF64);
    parse("w08d", &spec);
    cr_assert_eq(spec.length, LENGTH_W8);
    parse("w3d", &spec);
    cr_assert_eq(spec.error, FAILURE_INVALID);
    parse("wd", &spec);
    cr_assert_eq(spec.error, FAILURE_INVALID);
}

Test(spec, unfinished_has_no_conversion)
{
    spec_t spec;

    parse("-5", &spec);
    cr_assert_eq(spec.conversion, '\0');
    cr_assert_eq(*spec.end, '\0');
}

Test(spec, classifies_like_glibc)
{
    spec_t spec;

    parse("lc", &spec);
    cr_assert(spec_is_wide(&spec));
    parse("hc", &spec);
    cr_assert_not(spec_is_wide(&spec));
    parse("Lf", &spec);
    cr_assert(spec_is_long_double(&spec));
    parse("llf", &spec);
    cr_assert(spec_is_long_double(&spec));
    parse("lf", &spec);
    cr_assert_not(spec_is_long_double(&spec));
}
