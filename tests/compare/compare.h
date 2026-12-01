/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Runs one format through my_printf and glibc, side by side
*/

#ifndef COMPARE_H_
    #define COMPARE_H_

    #include <stdbool.h>
    #include <stddef.h>

/*
** Formats with my_printf's engine and glibc's vsnprintf, then compares the
** bytes and the return value. errno is not compared: the subject forbids
** the C library, errno included. When a target is watched (a "%n" is in
** the format), the bytes stored there are compared too.
*/
bool compare(const char *format, ...);
void compare_watch(void *target, size_t size);
void compare_report(const char *suite);
unsigned long compare_failures(void);

    #define COMPARE_STARS(format, star_width, width, star_precision, \
        precision, value) \
        ((star_width) && (star_precision) \
            ? compare(format, width, precision, value) \
            : (star_width) ? compare(format, width, value) \
            : (star_precision) ? compare(format, precision, value) \
            : compare(format, value))

#endif /* !COMPARE_H_ */
