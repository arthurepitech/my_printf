/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Runs one case in a child process and collects everything it produced
*/

#include "golden.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define FILL 0xa5

typedef struct child_report_s {
    int returned;
    int error;
    long long counts[COUNTS_MAX];
    size_t count_count;
    unsigned char buffer[BUFFER_MAX];
} child_report_t;

static child_report_t report;

static long long read_target(const golden_arg_t *arg)
{
    if (arg->size == 1)
        return *(signed char *)arg->target;
    if (arg->size == 2)
        return *(short *)arg->target;
    if (arg->size == 4)
        return *(int *)arg->target;
    return *(long long *)arg->target;
}

static void reset_targets(const golden_case_t *test)
{
    for (size_t k = 0; k < test->arg_count; k++) {
        if (test->args[k].target != NULL)
            memset(test->args[k].target, 0x5a, test->args[k].size);
    }
}

static void write_all(int fd, const void *data, size_t size)
{
    const char *bytes = data;
    ssize_t written = 0;

    while (size > 0) {
        written = write(fd, bytes, size);
        if (written <= 0)
            _exit(3);
        bytes += written;
        size -= (size_t)written;
    }
}

static void run_child(const golden_case_t *test, int api, int out, int back)
{
    char *buffer = test->buffer > 0 ? (char *)report.buffer : NULL;

    dup2(out, STDOUT_FILENO);
    memset(report.buffer, FILL, sizeof(report.buffer));
    reset_targets(test);
    errno = 0;
    report.returned = test->run(api, buffer, test->buffer);
    report.error = report.returned < 0 ? errno : 0;
    fflush(stdout);
    for (size_t k = 0; k < test->arg_count; k++) {
        if (test->args[k].target != NULL && report.count_count < COUNTS_MAX)
            report.counts[report.count_count++] = read_target(&test->args[k]);
    }
    write_all(back, &report, sizeof(report));
    _exit(0);
}

/* Reads the child's output whatever its size: length, hash, first bytes. */
static void drain(int fd, capture_t *capture)
{
    unsigned char chunk[65536];
    ssize_t got = 0;
    unsigned long long hash = 0xcbf29ce484222325ULL;

    capture->result.length = 0;
    while ((got = read(fd, chunk, sizeof(chunk))) > 0) {
        for (ssize_t i = 0; i < got; i++) {
            if (capture->result.length + (size_t)i < HEAD_MAX)
                capture->head[capture->result.length + (size_t)i] = chunk[i];
            hash = (hash ^ chunk[i]) * 0x100000001b3ULL;
        }
        capture->result.length += (unsigned long long)got;
    }
    capture->result.hash = hash;
}

static void read_report(int fd, const golden_case_t *test, capture_t *capture)
{
    size_t done = 0;
    ssize_t got = 0;

    while (done < sizeof(report)
        && (got = read(fd, (char *)&report + done, sizeof(report) - done)) > 0)
        done += (size_t)got;
    capture->result.returned = report.returned;
    capture->result.error = report.error;
    memcpy(capture->counts, report.counts, sizeof(report.counts));
    capture->count_count = report.count_count;
    memcpy(capture->buffer, report.buffer, sizeof(report.buffer));
    if (test->buffer == 0)
        capture->stored = 0;
    else if (report.returned >= 0)
        capture->stored = (size_t)report.returned < test->buffer - 1
            ? (size_t)report.returned : test->buffer - 1;
    else
        capture->stored = strnlen((char *)report.buffer, test->buffer);
    capture->buffer_intact = test->buffer == 0
        || report.buffer[capture->stored] == 0;
    for (size_t i = capture->stored + 1; i < sizeof(report.buffer)
        && test->buffer > 0; i++)
        capture->buffer_intact &= report.buffer[i] == FILL;
}

void capture_run(const golden_case_t *test, int api, capture_t *capture)
{
    int out[2];
    int back[2];
    int status = 0;
    pid_t child = 0;

    memset(capture, 0, sizeof(*capture));
    memset(&report, 0, sizeof(report));
    if (pipe(out) != 0 || pipe(back) != 0)
        _exit(4);
    fflush(stdout);
    child = fork();
    if (child == 0) {
        close(out[0]);
        close(back[0]);
        run_child(test, api, out[1], back[1]);
    }
    close(out[1]);
    close(back[1]);
    drain(out[0], capture);
    read_report(back[0], test, capture);
    close(out[0]);
    close(back[0]);
    waitpid(child, &status, 0);
    capture->signal = WIFSIGNALED(status) ? WTERMSIG(status)
        : WEXITSTATUS(status) != 0 ? -WEXITSTATUS(status) : 0;
}

const char *errno_name(int error)
{
    if (error == EINVAL)
        return "EINVAL";
    if (error == EOVERFLOW)
        return "EOVERFLOW";
    if (error == EILSEQ)
        return "EILSEQ";
    return error == 0 ? NULL : "EOTHER";
}
