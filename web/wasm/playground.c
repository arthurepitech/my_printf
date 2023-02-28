/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** WebAssembly entry points of the playground: the bonus build of my_printf
** (the engine of my_snprintf), and the vsnprintf of Emscripten's C library
** (musl) as a reference, on the same arguments
*/

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "printer.h"

/*
** In the wasm32 C ABI, a variadic call stores its arguments in a buffer
** of linear memory and va_list is a pointer to that buffer. The page lays
** the arguments out there the way clang does (4 byte slots, 8 byte
** alignment for 64 and 128 bit values), so both functions read them with
** va_arg exactly as they would from a real call.
*/
_Static_assert(sizeof(va_list) == sizeof(void *), "va_list is a pointer");

/* errno values differ between Linux and WebAssembly: report them by kind. */
typedef enum playground_error_e {
    PLAYGROUND_OK,
    PLAYGROUND_EINVAL,
    PLAYGROUND_EOVERFLOW,
    PLAYGROUND_EILSEQ,
    PLAYGROUND_OTHER
} playground_error_t;

static playground_error_t last_error = PLAYGROUND_OK;

static playground_error_t error_kind(int result)
{
    if (result >= 0)
        return PLAYGROUND_OK;
    if (errno == EINVAL)
        return PLAYGROUND_EINVAL;
    if (errno == EOVERFLOW)
        return PLAYGROUND_EOVERFLOW;
    if (errno == EILSEQ)
        return PLAYGROUND_EILSEQ;
    return PLAYGROUND_OTHER;
}

/* my_printf sets no errno (the subject forbids it): nothing to report. */
int playground_mine(char *buffer, size_t size, const char *format,
    void *arguments)
{
    printer_t printer;
    va_list list;

    memcpy(&list, &arguments, sizeof(list));
    output_to_string(&printer.out, buffer, size);
    last_error = PLAYGROUND_OK;
    return printer_run(&printer, format, &list);
}

int playground_reference(char *buffer, size_t size, const char *format,
    void *arguments)
{
    va_list list;
    int result = 0;

    memcpy(&list, &arguments, sizeof(list));
    errno = 0;
    result = vsnprintf(buffer, size, format, list);
    last_error = error_kind(result);
    return result;
}

int playground_error(void)
{
    return (int)last_error;
}
