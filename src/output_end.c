/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** End of a call: failure, final flush, return value
*/

#include <errno.h>
#include <limits.h>
#include "output.h"

/*
** A format error stops the call. glibc then drops its partial staging
** block; complete blocks are already on the descriptor. A string keeps
** everything written so far.
*/
void output_fail(output_t *out, int error)
{
    size_t keep = 0;

    if (out->error != 0)
        return;
    if (!out->to_string && out->total > 0)
        keep = (out->total - 1) / out->block * out->block;
    if (!out->to_string && keep > out->flushed)
        output_flush(out, keep - out->flushed);
    out->pending = 0;
    if (out->error == 0)
        out->error = error;
}

static void terminate_string(output_t *out)
{
    size_t end = out->total;

    if (out->string == NULL || out->capacity == 0)
        return;
    if (end > out->capacity - 1)
        end = out->capacity - 1;
    out->string[end] = '\0';
}

/* Past INT_MAX bytes everything is still written, and the call fails. */
int output_finish(output_t *out)
{
    if (!out->to_string && out->error == 0 && out->pending > 0)
        output_flush(out, out->pending);
    terminate_string(out);
    if (out->error != 0) {
        errno = out->error;
        return -1;
    }
    if (out->total > INT_MAX) {
        errno = EOVERFLOW;
        return -1;
    }
    return (int)out->total;
}
