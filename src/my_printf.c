/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** my_printf: formatted output to the standard output
*/

#include <unistd.h>
#include "my_printf.h"
#include "printer.h"

/* The output buffer lives on the stack: nothing to allocate or free. */
int my_printf(const char *format, ...)
{
    printer_t printer;
    va_list args;
    int result = 0;

    va_start(args, format);
    output_to_fd(&printer.out, STDOUT_FILENO, OUTPUT_BLOCK_PRINTF);
    result = printer_run(&printer, format, &args);
    va_end(args);
    return result;
}
