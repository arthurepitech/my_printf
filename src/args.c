/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Reads integer arguments with the exact type the length modifier names
*/

#include <limits.h>
#include <stdint.h>
#include "printer.h"

/*
** Types narrower than int arrive promoted to int: they are read as int,
** then converted, which truncates like glibc ("%hhd" of 300 is 44).
*/
#if INT_FAST16_MAX < INT_MAX
    #define READ_FAST16(list) ((int_fast16_t)va_arg(list, int))
#else
    #define READ_FAST16(list) va_arg(list, int_fast16_t)
#endif

/* The signed type of the width of size_t, without an overflowing cast. */
static intmax_t signed_size(size_t value)
{
    if (value <= SIZE_MAX / 2)
        return (intmax_t)value;
    return -(intmax_t)(SIZE_MAX - value) - 1;
}

static intmax_t fetch_signed_bits(args_t *args, length_t length)
{
    switch (length) {
    case LENGTH_W8:
    case LENGTH_WF8:
        return (int8_t)va_arg(*args->list, int);
    case LENGTH_W16:
        return (int16_t)va_arg(*args->list, int);
    case LENGTH_W32:
        return va_arg(*args->list, int32_t);
    case LENGTH_WF16:
        return READ_FAST16(*args->list);
    case LENGTH_WF32:
        return va_arg(*args->list, int_fast32_t);
    default:
        return va_arg(*args->list, int64_t);
    }
}

intmax_t fetch_signed(args_t *args, length_t length)
{
    switch (length) {
    case LENGTH_NONE:
        return va_arg(*args->list, int);
    case LENGTH_HH:
        return (signed char)va_arg(*args->list, int);
    case LENGTH_H:
        return (short)va_arg(*args->list, int);
    case LENGTH_L:
        return va_arg(*args->list, long);
    case LENGTH_LL:
        return va_arg(*args->list, long long);
    case LENGTH_J:
        return va_arg(*args->list, intmax_t);
    case LENGTH_Z:
        return signed_size(va_arg(*args->list, size_t));
    case LENGTH_T:
        return va_arg(*args->list, ptrdiff_t);
    default:
        return fetch_signed_bits(args, length);
    }
}

static uintmax_t fetch_unsigned_bits(args_t *args, length_t length)
{
    switch (length) {
    case LENGTH_W8:
    case LENGTH_WF8:
        return (uint8_t)va_arg(*args->list, int);
    case LENGTH_W16:
        return (uint16_t)va_arg(*args->list, int);
    case LENGTH_W32:
        return va_arg(*args->list, uint32_t);
    case LENGTH_WF16:
        return (uint_fast16_t)READ_FAST16(*args->list);
    case LENGTH_WF32:
        return va_arg(*args->list, uint_fast32_t);
    default:
        return va_arg(*args->list, uint64_t);
    }
}

uintmax_t fetch_unsigned(args_t *args, length_t length)
{
    switch (length) {
    case LENGTH_NONE:
        return va_arg(*args->list, unsigned int);
    case LENGTH_HH:
        return (unsigned char)va_arg(*args->list, int);
    case LENGTH_H:
        return (unsigned short)va_arg(*args->list, int);
    case LENGTH_L:
        return va_arg(*args->list, unsigned long);
    case LENGTH_LL:
        return va_arg(*args->list, unsigned long long);
    case LENGTH_J:
        return va_arg(*args->list, uintmax_t);
    case LENGTH_Z:
        return va_arg(*args->list, size_t);
    case LENGTH_T:
        return (size_t)va_arg(*args->list, ptrdiff_t);
    default:
        return fetch_unsigned_bits(args, length);
    }
}
