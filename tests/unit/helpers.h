/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Shared helpers of the unit tests
*/

#ifndef HELPERS_H_
    #define HELPERS_H_

    #include <criterion/criterion.h>
    #include <criterion/redirect.h>
    #include <stdio.h>
    #include <string.h>
    #include "my_printf.h"

/*
** The core library only exports my_printf: these run the same engine into
** a string or a descriptor, the way bonus/ builds snprintf and dprintf.
*/
int test_snprintf(char *buffer, size_t size, const char *format, ...);
int test_dprintf(int fd, const char *format, ...);

/* The engine must produce expected and return its length. */
    #define EXPECT(expected, ...) \
        do { \
            char buffer_[1024]; \
            int length_ = test_snprintf(buffer_, sizeof(buffer_), \
                __VA_ARGS__); \
            cr_assert_str_eq(buffer_, expected); \
            cr_assert_eq(length_, (int)strlen(expected)); \
        } while (0)

/* Reads what a function wrote to a pipe it was given as fd. */
size_t read_pipe(int fd, char *buffer, size_t size);

#endif /* !HELPERS_H_ */
