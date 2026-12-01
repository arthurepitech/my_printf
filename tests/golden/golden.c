/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Golden cases: my_snprintf, my_printf and my_dprintf against what glibc
** printed for the same calls (tests/golden/glibc.json). For each API: the
** bytes, the return value, errno and the values stored by %n.
** Usage: golden_tests [--skip-huge]
*/

#include "golden.h"
#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "my_printf.h"

#define SNPRINTF my_snprintf
#define PRINTF my_printf
#define DPRINTF my_dprintf
#include "cases.gen.c"

static void show_bytes(const char *label, const unsigned char *bytes,
    size_t length)
{
    fprintf(stderr, "    %-6s \"", label);
    for (size_t i = 0; i < length && i < 200; i++) {
        if (bytes[i] < 32 || bytes[i] > 126)
            fprintf(stderr, "\\x%02x", bytes[i]);
        else
            fputc(bytes[i], stderr);
    }
    fprintf(stderr, "%s\"\n", length > 200 ? "..." : "");
}

static bool check_snprintf(const golden_case_t *test)
{
    capture_t capture;
    bool same = true;

    capture_run(test, API_SNPRINTF, &capture);
    same = capture.signal == 0 && capture.result.returned == test->returned
        && capture.result.error == test->error
        && capture.stored == test->stored_length
        && memcmp(capture.buffer, test->stored, test->stored_length) == 0
        && capture.buffer_intact && capture.count_count == test->count_count;
    for (size_t k = 0; same && k < test->count_count; k++)
        same = capture.counts[k] == test->counts[k];
    if (same)
        return true;
    fprintf(stderr, "FAIL %s my_snprintf(\"%s\"): returned %d errno %d "
        "(glibc %d errno %d)%s%s\n", test->key, test->format,
        capture.result.returned, capture.result.error, test->returned,
        test->error, capture.buffer_intact ? "" : ", wrote past the end",
        capture.signal != 0 ? ", crashed" : "");
    show_bytes("mine", capture.buffer, capture.stored);
    show_bytes("glibc", (const unsigned char *)test->stored,
        test->stored_length);
    return false;
}

static bool check_descriptor(const golden_case_t *test, int api,
    const api_result_t *expected)
{
    capture_t capture;
    const char *name = api == API_PRINTF ? "my_printf" : "my_dprintf";

    capture_run(test, api, &capture);
    if (capture.signal == 0 && capture.result.returned == expected->returned
        && capture.result.error == expected->error
        && capture.result.length == expected->length
        && capture.result.hash == expected->hash)
        return true;
    fprintf(stderr, "FAIL %s %s(\"%s\"): returned %d errno %d, %llu bytes "
        "(glibc %d errno %d, %llu bytes)%s\n", test->key, name, test->format,
        capture.result.returned, capture.result.error,
        capture.result.length, expected->returned, expected->error,
        expected->length, capture.signal != 0 ? ", crashed" : "");
    show_bytes("mine", capture.head, capture.result.length < HEAD_MAX
        ? (size_t)capture.result.length : HEAD_MAX);
    return false;
}

int main(int argc, char **argv)
{
    bool skip_huge = argc > 1 && strcmp(argv[1], "--skip-huge") == 0;
    unsigned int passed = 0;
    unsigned int failed = 0;
    unsigned int skipped = 0;

    for (size_t i = 0; i < CASE_COUNT; i++) {
        if (skip_huge && CASES[i].huge) {
            skipped++;
            continue;
        }
        if (check_snprintf(&CASES[i])
            & check_descriptor(&CASES[i], API_PRINTF, &CASES[i].printed)
            & check_descriptor(&CASES[i], API_DPRINTF, &CASES[i].descriptor))
            passed++;
        else
            failed++;
    }
    printf("golden: %u cases identical to glibc on snprintf, printf and "
        "dprintf, %u different, %u skipped\n", passed, failed, skipped);
    return failed == 0 ? 0 : 1;
}
