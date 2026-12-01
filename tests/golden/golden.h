/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** The golden cases: arguments, expected results, and the capture of a run
*/

#ifndef GOLDEN_H_
    #define GOLDEN_H_

    #define _GNU_SOURCE
    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>
    #include <wchar.h>

    #define API_SNPRINTF 0
    #define API_PRINTF 1
    #define API_DPRINTF 2
    #define BUFFER_MAX 20000
    #define HEAD_MAX 4096
    #define COUNTS_MAX 4

typedef struct golden_arg_s {
    const char *type;
    long long i;
    unsigned long long u;
    double d;
    long double ld;
    char *s;
    wchar_t *w;
    void *target;
    size_t size;
} golden_arg_t;

/* What printf and dprintf left on the descriptor: length and FNV-1a hash. */
typedef struct api_result_s {
    int returned;
    int error;
    unsigned long long length;
    unsigned long long hash;
} api_result_t;

typedef struct golden_case_s {
    const char *key;
    const char *format;
    int (*run)(int api, char *buffer, size_t size);
    golden_arg_t *args;
    size_t arg_count;
    size_t buffer;
    bool huge;
    bool native;
    int returned;
    int error;
    const char *stored;
    size_t stored_length;
    const long long *counts;
    size_t count_count;
    api_result_t printed;
    api_result_t descriptor;
} golden_case_t;

/* One run of one API in a child process, so that a crash is a result. */
typedef struct capture_s {
    api_result_t result;
    unsigned char head[HEAD_MAX];
    unsigned char buffer[BUFFER_MAX];
    size_t stored;
    bool buffer_intact;
    long long counts[COUNTS_MAX];
    size_t count_count;
    int signal;
} capture_t;

void capture_run(const golden_case_t *test, int api, capture_t *capture);
const char *errno_name(int error);

#endif /* !GOLDEN_H_ */
