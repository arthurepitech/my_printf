/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Public interface: the printf family, formatted exactly like glibc
*/

#ifndef MY_PRINTF_H_
    #define MY_PRINTF_H_

    #include <stdarg.h>
    #include <stddef.h>

    #if defined(__GNUC__)
        #define MY_PRINTF_CHECK(string_index, first_to_check) \
            __attribute__((format(printf, string_index, first_to_check)))
    #else
        #define MY_PRINTF_CHECK(string_index, first_to_check)
    #endif

/*
** Same contract as the glibc functions of the same name, in the C locale:
** the number of bytes produced, or -1 with errno set (EOVERFLOW past
** INT_MAX bytes, EINVAL for an unfinished specification, EILSEQ for a wide
** character outside ASCII, or the error of write(2)).
*/
int my_printf(const char *format, ...) MY_PRINTF_CHECK(1, 2);
int my_vprintf(const char *format, va_list args) MY_PRINTF_CHECK(1, 0);
int my_dprintf(int fd, const char *format, ...) MY_PRINTF_CHECK(2, 3);
int my_vdprintf(int fd, const char *format, va_list args)
    MY_PRINTF_CHECK(2, 0);
int my_snprintf(char *buffer, size_t size, const char *format, ...)
    MY_PRINTF_CHECK(3, 4);
int my_vsnprintf(char *buffer, size_t size, const char *format,
    va_list args) MY_PRINTF_CHECK(3, 0);

#endif /* !MY_PRINTF_H_ */
