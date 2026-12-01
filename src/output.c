/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Output path: descriptor staging buffer or bounded string
*/

#include <unistd.h>
#include "output.h"

void output_to_fd(output_t *out, int fd, size_t block)
{
    out->to_string = false;
    out->fd = fd;
    out->string = NULL;
    out->capacity = 0;
    out->block = block;
    out->pending = 0;
    out->flushed = 0;
    out->total = 0;
    out->error = FAILURE_NONE;
}

void output_to_string(output_t *out, char *string, size_t capacity)
{
    output_to_fd(out, -1, 1);
    out->to_string = true;
    out->string = string;
    out->capacity = capacity;
}

/*
** A short write is resumed. A failed one fails the call: telling EINTR
** apart would need errno, which the subject forbids (glibc gives up too).
*/
void output_flush(output_t *out, size_t count)
{
    size_t done = 0;
    ssize_t written = 0;

    while (done < count && out->error == 0) {
        written = write(out->fd, out->buffer + done, count - done);
        if (written > 0)
            done += (size_t)written;
        else
            out->error = FAILURE_WRITE;
    }
    out->flushed += done;
    out->pending = 0;
}

/*
** Room for the next bytes: the descriptor buffer is flushed only when full
** and more bytes arrive. Past the end of a string, bytes are only counted.
*/
static size_t make_room(output_t *out, char **at)
{
    size_t stored = out->total;

    if (!out->to_string) {
        if (out->pending == OUTPUT_BUFFER_SIZE)
            output_flush(out, out->pending);
        *at = out->buffer + out->pending;
        return OUTPUT_BUFFER_SIZE - out->pending;
    }
    if (out->string == NULL || stored + 1 >= out->capacity) {
        *at = NULL;
        return (size_t)-1;
    }
    *at = out->string + stored;
    return out->capacity - 1 - stored;
}

static void advance(output_t *out, size_t count)
{
    out->total += count;
    if (!out->to_string)
        out->pending += count;
}

/* Copies bytes, or repeats fill when bytes is NULL. */
static void put(output_t *out, const char *bytes, char fill, size_t count)
{
    char *at = NULL;
    size_t chunk = 0;

    while (count > 0 && out->error == 0) {
        chunk = make_room(out, &at);
        if (chunk > count)
            chunk = count;
        for (size_t i = 0; at != NULL && i < chunk; i++)
            at[i] = bytes != NULL ? bytes[i] : fill;
        if (out->error == 0)
            advance(out, chunk);
        if (bytes != NULL)
            bytes += chunk;
        count -= chunk;
    }
}

void output_bytes(output_t *out, const char *bytes, size_t count)
{
    put(out, bytes, '\0', count);
}

void output_repeat(output_t *out, char c, size_t count)
{
    put(out, NULL, c, count);
}
