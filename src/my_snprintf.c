/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** snprintf: formatted output to a bounded string
*/

#include "my_printf.h"
#include "printer.h"

/*
** At most size - 1 bytes are stored, always followed by '\0' when size is
** not 0; the return value counts every byte, stored or not.
*/
int my_vsnprintf(char *buffer, size_t size, const char *format,
    va_list args)
{
    printer_t printer;

    output_to_string(&printer.out, buffer, size);
    return printer_run(&printer, format, args);
}

int my_snprintf(char *buffer, size_t size, const char *format, ...)
{
    va_list args;
    int result = 0;

    va_start(args, format);
    result = my_vsnprintf(buffer, size, format, args);
    va_end(args);
    return result;
}
