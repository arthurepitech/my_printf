/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Public interface, named as in the subject: my_printf, formatted exactly
** like glibc
*/

#ifndef MY_H_
    #define MY_H_

    #if defined(__GNUC__)
        #define MY_PRINTF_CHECK(string_index, first_to_check) \
            __attribute__((format(printf, string_index, first_to_check)))
    #else
        #define MY_PRINTF_CHECK(string_index, first_to_check)
    #endif

/*
** Same output and return value as glibc's printf in the C locale: the
** number of bytes written, or -1 (past INT_MAX bytes, for an unfinished
** specification, a wide character outside ASCII, or a failed write).
** Unlike glibc, errno is left alone: the subject forbids the C library,
** errno included.
*/
int my_printf(const char *format, ...) MY_PRINTF_CHECK(1, 2);

#endif /* !MY_H_ */
