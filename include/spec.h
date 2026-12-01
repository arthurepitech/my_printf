/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** One conversion specification: %[flags][width][.precision][length]conv
*/

#ifndef SPEC_H_
    #define SPEC_H_

    #include <stdarg.h>
    #include <stdbool.h>
    #include <stddef.h>
    #include "failure.h"

    #define FLAG_MINUS 0x01
    #define FLAG_PLUS 0x02
    #define FLAG_SPACE 0x04
    #define FLAG_HASH 0x08
    #define FLAG_ZERO 0x10
    #define FLAG_GROUP 0x20
    #define FLAG_I18N 0x40
    #define FLAG_STAR_LEFT 0x80

    #define PRECISION_NONE (-1)

/* The length modifier as written: L and q mean ll, Z means z. */
typedef enum length_e {
    LENGTH_NONE,
    LENGTH_HH,
    LENGTH_H,
    LENGTH_L,
    LENGTH_LL,
    LENGTH_J,
    LENGTH_Z,
    LENGTH_T,
    LENGTH_W8,
    LENGTH_W16,
    LENGTH_W32,
    LENGTH_W64,
    LENGTH_WF8,
    LENGTH_WF16,
    LENGTH_WF32,
    LENGTH_WF64
} length_t;

/*
** The caller's va_list, by address: the C standard lets several functions
** read it with va_arg that way, and the subject forbids va_copy.
*/
typedef struct args_s {
    va_list *list;
} args_t;

/*
** width is unsigned: "%*d" with INT_MIN asks for 2^31 columns.
** conversion is '\0' when the format ends inside the specification.
** error is FAILURE_OVERFLOW (width or precision past INT_MAX) or
** FAILURE_INVALID (bad wN).
*/
typedef struct spec_s {
    unsigned int flags;
    size_t width;
    int precision;
    length_t length;
    char conversion;
    const char *end;
    failure_t error;
} spec_t;

/*
** Parses the specification that starts after a '%'. args is NULL for a
** dry run (no '*' argument read). lenient is glibc's second mode, used
** after an unknown conversion: oversized numbers are ignored there.
*/
void spec_parse(const char *start, args_t *args, bool lenient, spec_t *spec);
const char *spec_length(const char *cursor, spec_t *spec);
bool spec_is_wide(const spec_t *spec);
bool spec_is_long_double(const spec_t *spec);

#endif /* !SPEC_H_ */
