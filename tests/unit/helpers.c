/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Shared helpers of the unit tests
*/

#include <unistd.h>
#include "helpers.h"
#include "printer.h"

int test_snprintf(char *buffer, size_t size, const char *format, ...)
{
    printer_t printer;
    va_list args;
    int result = 0;

    va_start(args, format);
    output_to_string(&printer.out, buffer, size);
    result = printer_run(&printer, format, &args);
    va_end(args);
    return result;
}

int test_dprintf(int fd, const char *format, ...)
{
    printer_t printer;
    va_list args;
    int result = 0;

    va_start(args, format);
    output_to_fd(&printer.out, fd, OUTPUT_BLOCK_DPRINTF);
    result = printer_run(&printer, format, &args);
    va_end(args);
    return result;
}

size_t read_pipe(int fd, char *buffer, size_t size)
{
    size_t done = 0;
    ssize_t got = 0;

    while (done + 1 < size && (got = read(fd, buffer + done,
        size - 1 - done)) > 0)
        done += (size_t)got;
    buffer[done] = '\0';
    return done;
}
