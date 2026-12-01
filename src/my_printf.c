/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** printf and dprintf: formatted output to a file descriptor
*/

#include <unistd.h>
#include "my_printf.h"
#include "printer.h"

/* The output buffer lives on the stack: nothing to allocate or free. */
static int print_to_fd(int fd, size_t block, const char *format,
    va_list args)
{
    printer_t printer;

    output_to_fd(&printer.out, fd, block);
    return printer_run(&printer, format, args);
}

int my_vprintf(const char *format, va_list args)
{
    return print_to_fd(STDOUT_FILENO, OUTPUT_BLOCK_PRINTF, format, args);
}

int my_printf(const char *format, ...)
{
    va_list args;
    int result = 0;

    va_start(args, format);
    result = my_vprintf(format, args);
    va_end(args);
    return result;
}

int my_vdprintf(int fd, const char *format, va_list args)
{
    return print_to_fd(fd, OUTPUT_BLOCK_DPRINTF, format, args);
}

int my_dprintf(int fd, const char *format, ...)
{
    va_list args;
    int result = 0;

    va_start(args, format);
    result = my_vdprintf(fd, format, args);
    va_end(args);
    return result;
}
