/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Side by side comparison with glibc, and failure reports
*/

#define _GNU_SOURCE

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "compare.h"
#include "printer.h"

#define BUFFER_SIZE 65536
#define REPORT_LIMIT 40

static char mine[BUFFER_SIZE];
static char reference[BUFFER_SIZE];
static unsigned long cases = 0;
static unsigned long failures = 0;
static unsigned char *watched = NULL;
static size_t watched_size = 0;
static unsigned char stored[2][16];

void compare_watch(void *target, size_t size)
{
    watched = target;
    watched_size = size;
}

/* Keeps what the last run stored through %n, then resets the target. */
static void snapshot(int index)
{
    if (watched == NULL)
        return;
    if (index >= 0)
        memcpy(stored[index], watched, watched_size);
    memset(watched, 0x5a, watched_size);
}

static void show(const char *label, const char *text, int result)
{
    size_t length = result < 0 ? strlen(text) : (size_t)result;

    if (length >= BUFFER_SIZE)
        length = BUFFER_SIZE - 1;
    fprintf(stderr, "  %-6s %4d \"", label, result);
    for (size_t i = 0; i < length && i < 160; i++) {
        if ((unsigned char)text[i] < 32 || (unsigned char)text[i] > 126)
            fprintf(stderr, "\\x%02x", (unsigned char)text[i]);
        else
            fputc(text[i], stderr);
    }
    fprintf(stderr, "%s\"\n", length > 160 ? "..." : "");
}

static bool same_output(int mine_result, int reference_result)
{
    size_t length = 0;

    if (mine_result != reference_result)
        return false;
    if (mine_result < 0)
        return strnlen(mine, BUFFER_SIZE) == strnlen(reference, BUFFER_SIZE)
            && memcmp(mine, reference, strnlen(mine, BUFFER_SIZE)) == 0;
    length = (size_t)mine_result < BUFFER_SIZE ? (size_t)mine_result
        : BUFFER_SIZE - 1;
    return memcmp(mine, reference, length + 1) == 0;
}

typedef struct run_s {
    int result;
    int error;
} run_t;

/* The engine of my_snprintf, given the va_list by address. */
static run_t run_mine(const char *format, va_list *args)
{
    printer_t printer;
    run_t run;

    memset(mine, 0x55, sizeof(mine));
    output_to_string(&printer.out, mine, sizeof(mine));
    run.result = printer_run(&printer, format, args);
    run.error = 0;
    snapshot(0);
    return run;
}

static run_t run_glibc(const char *format, va_list args)
{
    run_t run;

    memset(reference, 0x55, sizeof(reference));
    errno = 0;
    run.result = vsnprintf(reference, sizeof(reference), format, args);
    run.error = run.result < 0 ? errno : 0;
    snapshot(1);
    return run;
}

static void report(const char *format, run_t ours, run_t theirs,
    bool same_count)
{
    failures++;
    if (failures > REPORT_LIMIT)
        return;
    fprintf(stderr, "DIFF format \"%s\" (glibc errno %d%s)\n", format,
        theirs.error, same_count ? "" : ", %n differs");
    show("mine", mine, ours.result);
    show("glibc", reference, theirs.result);
}

bool compare(const char *format, ...)
{
    va_list args;
    va_list copy;
    run_t ours;
    run_t theirs;
    bool same_count = true;

    va_start(args, format);
    va_copy(copy, args);
    snapshot(-1);
    ours = run_mine(format, &args);
    theirs = run_glibc(format, copy);
    va_end(copy);
    va_end(args);
    cases++;
    if (watched != NULL)
        same_count = memcmp(stored[0], stored[1], watched_size) == 0;
    if (same_output(ours.result, theirs.result) && same_count)
        return true;
    report(format, ours, theirs, same_count);
    return false;
}

void compare_report(const char *suite)
{
    printf("%s: %lu cases, %lu identical to glibc, %lu different\n",
        suite, cases, cases - failures, failures);
}

unsigned long compare_failures(void)
{
    return failures;
}
