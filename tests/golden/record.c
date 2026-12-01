/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Records what glibc prints for every golden case, as JSON on stdout.
** The result is tests/golden/glibc.json (make reference, on glibc only).
*/

#include "golden.h"
#include <float.h>
#include <gnu/libc-version.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <sys/utsname.h>

#define SNPRINTF snprintf
#define PRINTF printf
#define DPRINTF dprintf
#include "cases.rec.c"

/* Each byte as one character (Latin-1), so that any output fits in JSON. */
static void print_bytes(const unsigned char *bytes, size_t length)
{
    putchar('"');
    for (size_t i = 0; i < length; i++) {
        if (bytes[i] == '"' || bytes[i] == '\\')
            printf("\\%c", bytes[i]);
        else if (bytes[i] < 0x20 || bytes[i] >= 0x7f)
            printf("\\u%04x", bytes[i]);
        else
            putchar(bytes[i]);
    }
    putchar('"');
}

static void print_errno(int error)
{
    const char *name = errno_name(error);

    if (name == NULL)
        printf("null");
    else
        printf("\"%s\"", name);
}

static bool is_one_of(const char *type, const char *const *names)
{
    for (size_t i = 0; names[i] != NULL; i++) {
        if (strcmp(type, names[i]) == 0)
            return true;
    }
    return false;
}

static void print_raw(const void *data, int size)
{
    const unsigned char *raw = data;

    printf(", \"bits\": \"");
    for (int i = size - 1; i >= 0; i--)
        printf("%02x", raw[i]);
    printf("\"");
}

/*
** The exact value each argument had, for the web playground to replay:
** integers in decimal, pointers in hexadecimal, floating point numbers as
** their bits (8 bytes for a double, the 10 bytes of an x87 long double).
*/
static void print_arg(const golden_arg_t *arg)
{
    static const char *const as_int[] = {"int", "char", NULL};
    static const char *const as_signed[] = {"long", "long long",
        "intmax_t", "ptrdiff_t", "int_fast32_t", NULL};
    static const char *const as_unsigned[] = {"unsigned long",
        "unsigned long long", "size_t", "uintmax_t", NULL};
    static const char *const as_unsigned_int[] = {"unsigned", "wint_t", NULL};

    printf("{\"type\": \"%s\"", arg->type);
    if (is_one_of(arg->type, as_int))
        printf(", \"value\": \"%d\"", (int)arg->i);
    if (is_one_of(arg->type, as_signed))
        printf(", \"value\": \"%lld\"", arg->i);
    if (is_one_of(arg->type, as_unsigned))
        printf(", \"value\": \"%llu\"", arg->u);
    if (is_one_of(arg->type, as_unsigned_int))
        printf(", \"value\": \"%u\"", (unsigned int)arg->u);
    if (strcmp(arg->type, "pointer") == 0)
        printf(", \"value\": \"0x%llx\"", arg->u);
    if (strcmp(arg->type, "double") == 0)
        print_raw(&arg->d, 8);
    if (strcmp(arg->type, "long double") == 0)
        print_raw(&arg->ld, 10);
    printf("}");
}

static void print_api(const capture_t *capture)
{
    printf("{\"returned\": %d, \"errno\": ", capture->result.returned);
    print_errno(capture->result.error);
    printf(", \"length\": %llu, \"hash\": \"%016llx\"}",
        capture->result.length, capture->result.hash);
}

static void print_snprintf(const capture_t *capture)
{
    printf("{\"returned\": %d, \"errno\": ", capture->result.returned);
    print_errno(capture->result.error);
    printf(", \"output\": ");
    print_bytes(capture->buffer, capture->stored);
    printf(", \"counts\": [");
    for (size_t k = 0; k < capture->count_count; k++)
        printf("%s%lld", k > 0 ? ", " : "", capture->counts[k]);
    printf("]}");
}

static void print_case(const golden_case_t *test, bool last)
{
    capture_t capture;

    printf("    \"%s\": {\n      \"args\": [", test->key);
    for (size_t k = 0; k < test->arg_count; k++) {
        printf(k > 0 ? ", " : "");
        print_arg(&test->args[k]);
    }
    printf("],\n      \"snprintf\": ");
    capture_run(test, API_SNPRINTF, &capture);
    print_snprintf(&capture);
    printf(",\n      \"printf\": ");
    capture_run(test, API_PRINTF, &capture);
    print_api(&capture);
    printf(",\n      \"dprintf\": ");
    capture_run(test, API_DPRINTF, &capture);
    print_api(&capture);
    printf("\n    }%s\n", last ? "" : ",");
}

int main(void)
{
    struct utsname machine;

    uname(&machine);
    printf("{\n  \"library\": \"glibc %s\",\n", gnu_get_libc_version());
    printf("  \"machine\": \"%s\",\n  \"cases\": {\n", machine.machine);
    for (size_t i = 0; i < CASE_COUNT; i++)
        print_case(&CASES[i], i + 1 == CASE_COUNT);
    printf("  }\n}\n");
    return 0;
}
