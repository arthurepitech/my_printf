/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Bonus interface: other versions of printf, and %b, %B, %S, %C
*/

#ifndef MY_PRINTF_BONUS_H_
    #define MY_PRINTF_BONUS_H_

    #include <stddef.h>
    #include "my_printf.h"

/*
** dprintf writes to fd, snprintf stores at most size - 1 bytes followed by
** '\0' and returns the full count. The va_list forms are left out: without
** va_copy, which the subject forbids, they could not hand their list on.
*/
int my_dprintf(int fd, const char *format, ...) MY_PRINTF_CHECK(2, 3);
int my_snprintf(char *buffer, size_t size, const char *format, ...)
    MY_PRINTF_CHECK(3, 4);

#endif /* !MY_PRINTF_BONUS_H_ */
