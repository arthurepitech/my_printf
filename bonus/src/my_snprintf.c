/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Bonus: snprintf and dprintf
*/

#include "my_printf_bonus.h"
#include "printer.h"

/*
** At most size - 1 bytes are stored, always followed by '\0' when size is
** not 0; the return value counts every byte, stored or not.
*/
int my_snprintf(char *buffer, size_t size, const char *format, ...)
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

int my_dprintf(int fd, const char *format, ...)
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
