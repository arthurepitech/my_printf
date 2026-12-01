/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Every flag combination, with literal and '*' widths and precisions,
** for every conversion and length modifier, on extreme values
*/

#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "compare.h"

#define FLAG_SET "-+ #0"

typedef struct shape_s {
    const char *width;
    const char *precision;
} shape_t;

/* '*' takes its value from the argument list: positive, negative, 0. */
static const shape_t SHAPES[] = {
    {"", ""}, {"", "."}, {"", ".0"}, {"", ".1"}, {"", ".4"}, {"", ".17"},
    {"1", ""}, {"6", ""}, {"6", ".0"}, {"6", ".2"}, {"14", ".9"},
    {"25", ""}, {"*", ""}, {"", ".*"}, {"*", ".*"}
};
static const int STAR_VALUES[] = {9, -9, 0, 2};

static char format[64];

static void build(unsigned int flags, const shape_t *shape,
    const char *length, char conversion)
{
    size_t used = 0;

    format[used++] = '[';
    format[used++] = '%';
    for (int i = 0; i < 5; i++) {
        if (flags & 1u << i)
            format[used++] = FLAG_SET[i];
    }
    used += (size_t)sprintf(format + used, "%s%s%s%c]", shape->width,
        shape->precision, length, conversion);
}

typedef void (*runner_t)(const shape_t *shape, int star, const void *value);

#define RUN_TYPED(type, shape, star, value) \
    COMPARE_STARS(format, (shape)->width[0] == '*', star, \
        strchr((shape)->precision, '*') != NULL, -star + 3, \
        *(const type *)(value))

static void run_int(const shape_t *shape, int star, const void *value)
{
    RUN_TYPED(int, shape, star, value);
}

static void run_long(const shape_t *shape, int star, const void *value)
{
    RUN_TYPED(long, shape, star, value);
}

static void run_long_long(const shape_t *shape, int star, const void *value)
{
    RUN_TYPED(long long, shape, star, value);
}

static void run_double(const shape_t *shape, int star, const void *value)
{
    RUN_TYPED(double, shape, star, value);
}

static void run_long_double(const shape_t *shape, int star,
    const void *value)
{
    RUN_TYPED(long double, shape, star, value);
}

static void run_pointer(const shape_t *shape, int star, const void *value)
{
    RUN_TYPED(void *, shape, star, value);
}

static void run_string(const shape_t *shape, int star, const void *value)
{
    RUN_TYPED(char *, shape, star, value);
}

static void run_wide_string(const shape_t *shape, int star,
    const void *value)
{
    RUN_TYPED(wchar_t *, shape, star, value);
}

/* One conversion and length, every flag set, shape and star value. */
static void sweep(const char *length, const char *conversions, runner_t run,
    const void *value)
{
    size_t shapes = sizeof(SHAPES) / sizeof(SHAPES[0]);
    size_t stars = sizeof(STAR_VALUES) / sizeof(STAR_VALUES[0]);

    for (size_t c = 0; conversions[c] != '\0'; c++)
        for (unsigned int flags = 0; flags < 32; flags++)
            for (size_t s = 0; s < shapes; s++)
                for (size_t k = 0; k < stars; k++) {
                    if (k > 0 && strchr(SHAPES[s].width, '*') == NULL
                        && strchr(SHAPES[s].precision, '*') == NULL)
                        break;
                    build(flags, &SHAPES[s], length, conversions[c]);
                    run(&SHAPES[s], STAR_VALUES[k], value);
                }
}

static void integers(void)
{
    static const int ints[] = {0, 1, -1, 7, 42, -42, 255, 256, 300, 65537,
        INT_MAX, INT_MIN, -129, 128};
    static const long longs[] = {0, -1, LONG_MAX, LONG_MIN, 4294967296L,
        123456789012L};
    static const long long long_longs[] = {0, 1, -1, LLONG_MAX, LLONG_MIN,
        1LL << 40, -(1LL << 33)};
    static const char *lengths_int[] = {"", "hh", "h"};
    static const char *lengths_long[] = {"l", "j", "z", "t"};
    static const char *lengths_long_long[] = {"ll", "L", "q"};

    for (size_t l = 0; l < 3; l++)
        for (size_t v = 0; v < sizeof(ints) / sizeof(ints[0]); v++)
            sweep(lengths_int[l], "diuoxXbB", run_int, &ints[v]);
    for (size_t l = 0; l < 4; l++)
        for (size_t v = 0; v < sizeof(longs) / sizeof(longs[0]); v++)
            sweep(lengths_long[l], "diuoxXbB", run_long, &longs[v]);
    for (size_t l = 0; l < 3; l++)
        for (size_t v = 0; v < 7; v++)
            sweep(lengths_long_long[l], "diuoxXbB", run_long_long,
                &long_longs[v]);
}

static void bit_widths(void)
{
    static const int ints[] = {0, -1, 300, 70000, INT_MIN};
    static const long long wide[] = {-1, LLONG_MIN, 5000000000LL};
    static const char *narrow[] = {"w8", "w16", "w32", "wf8"};
    static const char *large[] = {"w64", "wf16", "wf32", "wf64"};

    for (size_t l = 0; l < 4; l++)
        for (size_t v = 0; v < 5; v++)
            sweep(narrow[l], "dux", run_int, &ints[v]);
    for (size_t l = 0; l < 4; l++)
        for (size_t v = 0; v < 3; v++)
            sweep(large[l], "dux", run_long_long, &wide[v]);
}

static void floats(void)
{
    static const double doubles[] = {0.0, -0.0, 1.0, 0.5, 1.5, 2.5, -2.5,
        0.1, 0.125, 123.456, 9.9999995, 0.000123456, 1e-5, 99999.5, 1e15,
        1e21, 1e300, DBL_MAX, DBL_MIN, 4.9406564584124654e-324, INFINITY,
        -INFINITY, NAN, -NAN, 1.0 / 3, 0.05, 999999.5, 5e-5};
    static const long double long_doubles[] = {0.0L, -1.5L, 0.1L, 1e100L,
        LDBL_MAX, LDBL_MIN, LDBL_TRUE_MIN, 2.5L, 1.0L / 3};
    size_t count = sizeof(doubles) / sizeof(doubles[0]);

    for (size_t v = 0; v < count; v++)
        sweep("", "fFeEgGaA", run_double, &doubles[v]);
    for (size_t v = 0; v < count; v += 3)
        sweep("l", "fega", run_double, &doubles[v]);
    for (size_t v = 0; v < sizeof(long_doubles) / sizeof(long_doubles[0]);
        v++)
        sweep("L", "fFeEgGaA", run_long_double, &long_doubles[v]);
}

static void others(void)
{
    static const int chars[] = {'a', 0, 255, 321};
    static char *strings[] = {"", "hello", "a\tb", NULL};
    static wchar_t *wide_strings[] = {L"", L"hello", NULL};
    static void *pointers[] = {NULL, (void *)1, (void *)0xdeadbeef,
        (void *)UINTPTR_MAX};
    static const int wide_chars[] = {'z', 0};

    for (size_t v = 0; v < 4; v++)
        sweep("", "c", run_int, &chars[v]);
    for (size_t v = 0; v < 2; v++)
        sweep("l", "cC", run_int, &wide_chars[v]);
    for (size_t v = 0; v < 4; v++)
        sweep("", "s", run_string, &strings[v]);
    for (size_t v = 0; v < 3; v++)
        sweep("l", "sS", run_wide_string, &wide_strings[v]);
    for (size_t v = 0; v < 4; v++)
        sweep("", "p", run_pointer, &pointers[v]);
    sweep("", "%", run_int, &chars[0]);
    sweep("", "y", run_int, &chars[0]);
}

int main(void)
{
    integers();
    bit_widths();
    floats();
    others();
    compare_report("matrix");
    return compare_failures() == 0 ? 0 : 1;
}
