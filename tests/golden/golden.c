/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Golden cases: my_snprintf, my_printf and my_dprintf against what glibc
** printed for the same calls (tests/golden/glibc.json). For each API: the
** bytes, the return value, errno and the values stored by %n.
** Usage: golden_tests [--skip-huge]
**        golden_tests --native COMMIT > tests/golden/native.json
** With --native, only the cases WebAssembly cannot run are checked, and
** what my_printf printed for them is written as JSON for the web page.
*/

#include "golden.h"
#include "json.h"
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

static bool check_snprintf(const golden_case_t *test,
    const capture_t *capture)
{
    bool same = capture->signal == 0
        && capture->result.returned == test->returned
        && capture->result.error == test->error
        && capture->stored == test->stored_length
        && memcmp(capture->buffer, test->stored, test->stored_length) == 0
        && capture->buffer_intact && capture->count_count == test->count_count;

    for (size_t k = 0; same && k < test->count_count; k++)
        same = capture->counts[k] == test->counts[k];
    if (same)
        return true;
    fprintf(stderr, "FAIL %s my_snprintf(\"%s\"): returned %d errno %d "
        "(glibc %d errno %d)%s%s\n", test->key, test->format,
        capture->result.returned, capture->result.error, test->returned,
        test->error, capture->buffer_intact ? "" : ", wrote past the end",
        capture->signal != 0 ? ", crashed" : "");
    show_bytes("mine", capture->buffer, capture->stored);
    show_bytes("glibc", (const unsigned char *)test->stored,
        test->stored_length);
    return false;
}

static bool check_descriptor(const golden_case_t *test, int api,
    const api_result_t *expected, const capture_t *capture)
{
    const char *name = api == API_PRINTF ? "my_printf" : "my_dprintf";

    if (capture->signal == 0 && capture->result.returned == expected->returned
        && capture->result.error == expected->error
        && capture->result.length == expected->length
        && capture->result.hash == expected->hash)
        return true;
    fprintf(stderr, "FAIL %s %s(\"%s\"): returned %d errno %d, %llu bytes "
        "(glibc %d errno %d, %llu bytes)%s\n", test->key, name, test->format,
        capture->result.returned, capture->result.error,
        capture->result.length, expected->returned, expected->error,
        expected->length, capture->signal != 0 ? ", crashed" : "");
    show_bytes("mine", capture->head, capture->result.length < HEAD_MAX
        ? (size_t)capture->result.length : HEAD_MAX);
    return false;
}

/* The three ways out of one case; captures[] keeps what each produced. */
static bool check_case(const golden_case_t *test, capture_t *captures)
{
    bool same = true;

    capture_run(test, API_SNPRINTF, &captures[0]);
    capture_run(test, API_PRINTF, &captures[1]);
    capture_run(test, API_DPRINTF, &captures[2]);
    same &= check_snprintf(test, &captures[0]);
    same &= check_descriptor(test, API_PRINTF, &test->printed, &captures[1]);
    same &= check_descriptor(test, API_DPRINTF, &test->descriptor,
        &captures[2]);
    return same;
}

static void print_recorded(const golden_case_t *test,
    const capture_t *captures, bool first)
{
    printf("%s    \"%s\": {\n      \"snprintf\": ", first ? "" : ",\n",
        test->key);
    json_snprintf(&captures[0]);
    printf(",\n      \"printf\": ");
    json_descriptor(&captures[1]);
    printf(",\n      \"dprintf\": ");
    json_descriptor(&captures[2]);
    printf("\n    }");
}

/* Fails like the other runs when my_printf differs from glibc. */
static int record_native(const char *commit)
{
    static capture_t captures[3];
    unsigned int failed = 0;
    unsigned int recorded = 0;

    printf("{\n  \"commit\": ");
    json_bytes((const unsigned char *)commit, strlen(commit));
    printf(",\n  \"machine\": ");
    json_machine();
    printf(",\n  \"cases\": {\n");
    for (size_t i = 0; i < CASE_COUNT; i++) {
        if (!CASES[i].native)
            continue;
        failed += !check_case(&CASES[i], captures);
        print_recorded(&CASES[i], captures, recorded++ == 0);
    }
    printf("\n  }\n}\n");
    fprintf(stderr, "native: %u cases recorded on this machine, %u different "
        "from glibc\n", recorded, failed);
    return failed == 0 ? 0 : 1;
}

int main(int argc, char **argv)
{
    static capture_t captures[3];
    bool skip_huge = argc > 1 && strcmp(argv[1], "--skip-huge") == 0;
    unsigned int passed = 0;
    unsigned int failed = 0;
    unsigned int skipped = 0;

    if (argc > 2 && strcmp(argv[1], "--native") == 0)
        return record_native(argv[2]);
    for (size_t i = 0; i < CASE_COUNT; i++) {
        if (skip_huge && CASES[i].huge) {
            skipped++;
            continue;
        }
        if (check_case(&CASES[i], captures))
            passed++;
        else
            failed++;
    }
    printf("golden: %u cases identical to glibc on snprintf, printf and "
        "dprintf, %u different, %u skipped\n", passed, failed, skipped);
    return failed == 0 ? 0 : 1;
}
