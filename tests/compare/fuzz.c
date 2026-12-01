/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Random format strings compared with glibc. Deterministic: the same seed
** replays the same cases. Usage: fuzz_tests [seed] [runs]
*/

#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "compare.h"

static uint64_t state = 0x9e3779b97f4a7c15ULL;

/* xorshift64*: the same sequence on every machine. */
static uint64_t next_random(void)
{
    state ^= state >> 12;
    state ^= state << 25;
    state ^= state >> 27;
    return state * 0x2545f4914f6cdd1dULL;
}

static unsigned int pick(unsigned int count)
{
    return (unsigned int)(next_random() % count);
}

static const char *choose(const char *const *options, unsigned int count)
{
    return options[pick(count)];
}

typedef enum class_e {
    CLASS_INT, CLASS_LONG, CLASS_LONG_LONG, CLASS_DOUBLE, CLASS_LONG_DOUBLE,
    CLASS_STRING, CLASS_WIDE_STRING, CLASS_POINTER, CLASS_COUNT,
    CLASS_NONE
} class_t;

typedef struct spec_shape_s {
    char text[96];
    size_t used;
    int stars;
    int star_values[2];
    class_t argument;
    size_t count_size;
} spec_shape_t;

static void append(spec_shape_t *shape, const char *text)
{
    size_t length = strlen(text);

    memcpy(shape->text + shape->used, text, length + 1);
    shape->used += length;
}

/* Up to 4 flags, repeats allowed, a width (digits or '*'). */
static void add_flags_width(spec_shape_t *shape)
{
    char text[16];
    unsigned int count = pick(5);

    for (unsigned int i = 0; i < count; i++) {
        text[0] = "-+ #0'I"[pick(7)];
        text[1] = '\0';
        append(shape, text);
    }
    if (pick(3) == 0) {
        append(shape, "*");
        shape->star_values[shape->stars++] = (int)pick(81) - 40;
    } else if (pick(2) == 0) {
        sprintf(text, "%u", 1 + pick(40));
        append(shape, text);
    }
}

/* Half the time a precision: '.', '.' and digits, or ".*". */
static void add_flags_width_precision(spec_shape_t *shape)
{
    char text[16];

    add_flags_width(shape);
    if (pick(2) == 0)
        return;
    append(shape, ".");
    if (pick(3) == 0) {
        append(shape, "*");
        shape->star_values[shape->stars++] = (int)pick(50) - 8;
    } else if (pick(4) != 0) {
        sprintf(text, "%u", pick(30));
        append(shape, text);
    }
}

static const char *const INT_LENGTHS[] = {"", "hh", "h", "l", "ll", "j",
    "z", "t", "L", "q", "Z", "w8", "w16", "w32", "w64", "wf8", "wf16",
    "wf32", "wf64"};

/* The size of the argument a length modifier reads, on x86-64. */
static class_t integer_class(const char *length)
{
    if (strcmp(length, "ll") == 0 || strcmp(length, "L") == 0
        || strcmp(length, "q") == 0)
        return CLASS_LONG_LONG;
    if (length[0] == '\0' || length[0] == 'h' || strcmp(length, "w8") == 0
        || strcmp(length, "w16") == 0 || strcmp(length, "w32") == 0
        || strcmp(length, "wf8") == 0)
        return CLASS_INT;
    return CLASS_LONG;
}

static size_t count_size(const char *length)
{
    class_t kind = integer_class(length);

    if (strcmp(length, "hh") == 0 || strcmp(length, "w8") == 0
        || strcmp(length, "wf8") == 0)
        return 1;
    if (strcmp(length, "h") == 0 || strcmp(length, "w16") == 0)
        return 2;
    return kind == CLASS_INT ? sizeof(int) : 8;
}

static void add_letter(spec_shape_t *shape, const char *length, char letter)
{
    char text[2] = {letter, '\0'};

    append(shape, length);
    append(shape, text);
}

static void add_integer(spec_shape_t *shape)
{
    const char *length = choose(INT_LENGTHS, 19);

    shape->argument = integer_class(length);
    add_letter(shape, length, "diuoxXbB"[pick(8)]);
}

/* ll and L read a long double; l, h and nothing read a double. */
static void add_float(spec_shape_t *shape)
{
    static const char *const lengths[] = {"", "l", "L", "ll", "h"};
    const char *length = choose(lengths, 5);

    shape->argument = length[0] == 'L' || strcmp(length, "ll") == 0
        ? CLASS_LONG_DOUBLE : CLASS_DOUBLE;
    add_letter(shape, length, "fFeEgGaA"[pick(8)]);
}

static void add_text(spec_shape_t *shape)
{
    static const char *const lengths[] = {"", "l", "h", "hh"};
    const char *length = choose(lengths, 4);
    bool wide = strcmp(length, "l") == 0;
    char letter = pick(2) == 0 ? 's' : 'c';

    shape->argument = CLASS_INT;
    if (letter == 's')
        shape->argument = wide ? CLASS_WIDE_STRING : CLASS_STRING;
    add_letter(shape, length, letter);
}

static void add_other(spec_shape_t *shape, unsigned int family)
{
    const char *length = choose(INT_LENGTHS, 19);

    shape->argument = CLASS_NONE;
    if (family == 0) {
        shape->argument = CLASS_POINTER;
        add_letter(shape, "", 'p');
    } else if (family == 1) {
        shape->argument = CLASS_COUNT;
        shape->count_size = count_size(length);
        add_letter(shape, length, 'n');
    } else {
        add_letter(shape, "", family == 2 ? '%' : "ykvrDOU!&"[pick(9)]);
    }
}

static void add_conversion(spec_shape_t *shape)
{
    unsigned int family = pick(20);

    if (family < 8)
        add_integer(shape);
    else if (family < 13)
        add_float(shape);
    else if (family < 16)
        add_text(shape);
    else
        add_other(shape, family - 16);
}

static const char *const TEXTS[] = {"", "", "x", "ab ", "[", "]\n", "%%",
    "  ", "-"};

static void build(spec_shape_t *shape)
{
    memset(shape, 0, sizeof(*shape));
    append(shape, choose(TEXTS, 9));
    append(shape, "%");
    add_flags_width_precision(shape);
    add_conversion(shape);
    append(shape, choose(TEXTS, 9));
}

static long long random_integer(void)
{
    static const long long interesting[] = {0, 1, -1, 7, 8, 42, -42, 127,
        128, 255, 256, -129, 65535, 65536, INT_MAX, INT_MIN, UINT_MAX,
        LLONG_MAX, LLONG_MIN, 4294967296LL};

    if (pick(2) == 0)
        return interesting[pick(20)];
    return (long long)(next_random() >> pick(64));
}

static double random_double(void)
{
    static const double interesting[] = {0.0, -0.0, 0.5, 1.5, 2.5, 0.1,
        1e-7, 123456789.0, 1e22, 1e300, DBL_MAX, DBL_MIN,
        4.9406564584124654e-324, 9.5, 0.95, 0.0095, 999.9999, INFINITY,
        -INFINITY, NAN};
    uint64_t bits = next_random();
    double value = 0;

    if (pick(2) == 0)
        return interesting[pick(20)];
    memcpy(&value, &bits, sizeof(value));
    return value;
}

/*
** Mostly moderate exponents: the tiniest and largest long doubles cost
** milliseconds each to expand exactly, and the matrix already covers them.
*/
static long double random_long_double(void)
{
    long double significand = (long double)(next_random() >> 1);
    int exponent = (int)pick(600) - 300;

    if (pick(3) == 0)
        return (long double)random_double();
    if (pick(25) == 0)
        exponent = (int)pick(32800) - 16400;
    if (pick(2) == 0)
        significand = -significand;
    return ldexpl(significand, exponent - 63);
}

#define RUN_SHAPE(shape, value) \
    ((shape)->stars == 2 ? compare((shape)->text, (shape)->star_values[0], \
        (shape)->star_values[1], value) \
    : (shape)->stars == 1 ? compare((shape)->text, (shape)->star_values[0], \
        value) \
    : compare((shape)->text, value))

static void run_text(const spec_shape_t *shape)
{
    static char text[] = "fuzz text";
    static wchar_t wide[] = L"wide";
    bool null = pick(5) == 0;

    if (shape->argument == CLASS_STRING)
        RUN_SHAPE(shape, null ? NULL : text);
    else
        RUN_SHAPE(shape, null ? NULL : wide);
}

static void run_count(const spec_shape_t *shape)
{
    long long storage = 0;

    compare_watch(&storage, shape->count_size);
    RUN_SHAPE(shape, (void *)&storage);
    compare_watch(NULL, 0);
}

static void run_single(void)
{
    spec_shape_t shape;
    long long integer = random_integer();

    build(&shape);
    if (shape.argument == CLASS_INT)
        RUN_SHAPE(&shape, (int)integer);
    if (shape.argument == CLASS_LONG)
        RUN_SHAPE(&shape, (long)integer);
    if (shape.argument == CLASS_LONG_LONG)
        RUN_SHAPE(&shape, integer);
    if (shape.argument == CLASS_DOUBLE)
        RUN_SHAPE(&shape, random_double());
    if (shape.argument == CLASS_LONG_DOUBLE)
        RUN_SHAPE(&shape, random_long_double());
    if (shape.argument == CLASS_STRING || shape.argument == CLASS_WIDE_STRING)
        run_text(&shape);
    if (shape.argument == CLASS_POINTER)
        RUN_SHAPE(&shape, (void *)(uintptr_t)(pick(4) == 0 ? 0 : integer));
    if (shape.argument == CLASS_COUNT)
        run_count(&shape);
    if (shape.argument == CLASS_NONE)
        RUN_SHAPE(&shape, 0);
}

/*
** Several specifications that only read int arguments, so that one call
** fits them all: text, unknown conversions, '%%' and '*' mixed, sometimes
** ending inside a specification. The ints stay small, since any of them
** may become a '*' width: INT_MAX columns take glibc a second to print.
*/
static void run_sequence(void)
{
    static const char letters[] = "diuoxXc%yk";
    static const char *const lengths[] = {"", "", "hh", "h", "w8", "w32"};
    spec_shape_t shape;
    char format[512] = "";
    int a[12];
    unsigned int parts = 2 + pick(4);

    for (int i = 0; i < 12; i++)
        a[i] = (int)(random_integer() % 100000);
    for (unsigned int i = 0; i < parts; i++) {
        memset(&shape, 0, sizeof(shape));
        append(&shape, choose(TEXTS, 9));
        append(&shape, "%");
        add_flags_width_precision(&shape);
        if (i + 1 < parts || pick(4) != 0) {
            append(&shape, choose(lengths, 6));
            shape.text[shape.used++] = letters[pick(10)];
            shape.text[shape.used] = '\0';
        }
        strcat(format, shape.text);
    }
    compare(format, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8],
        a[9], a[10], a[11]);
}

int main(int argc, char **argv)
{
    unsigned long seed = argc > 1 ? strtoul(argv[1], NULL, 10) : 1;
    unsigned long runs = argc > 2 ? strtoul(argv[2], NULL, 10) : 100000;

    state ^= seed * 0x100000001b3ULL;
    for (unsigned long i = 0; i < runs; i++) {
        if (pick(10) < 7)
            run_single();
        else
            run_sequence();
    }
    compare_report("fuzz");
    return compare_failures() == 0 ? 0 : 1;
}
