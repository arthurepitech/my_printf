/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** The single output path: buffers, counts and reports errors
*/

#ifndef OUTPUT_H_
    #define OUTPUT_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include "failure.h"

    #define OUTPUT_BUFFER_SIZE 4096

/*
** glibc stages printf output in blocks of 128 bytes (2048 for dprintf).
** When a call fails half way, only its complete blocks have reached the
** descriptor: a failing call here leaves exactly the same bytes.
** Both sizes divide OUTPUT_BUFFER_SIZE.
*/
    #define OUTPUT_BLOCK_PRINTF 128
    #define OUTPUT_BLOCK_DPRINTF 2048

/*
** Either a descriptor (bytes staged in buffer) or a string of capacity
** bytes (snprintf: what does not fit is counted, not stored). total counts
** every byte produced, so it may exceed INT_MAX.
*/
typedef struct output_s {
    bool to_string;
    int fd;
    char *string;
    size_t capacity;
    size_t block;
    char buffer[OUTPUT_BUFFER_SIZE];
    size_t pending;
    size_t flushed;
    size_t total;
    failure_t error;
} output_t;

void output_to_fd(output_t *out, int fd, size_t block);
void output_to_string(output_t *out, char *string, size_t capacity);
void output_bytes(output_t *out, const char *bytes, size_t count);
void output_repeat(output_t *out, char c, size_t count);
void output_flush(output_t *out, size_t count);

void output_fail(output_t *out, failure_t error);
int output_finish(output_t *out);

#endif /* !OUTPUT_H_ */
