/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** p (pointer) and n (stores the count of bytes written so far)
*/

#include <stdint.h>
#include "printer.h"

/*
** glibc prints a non null pointer as "%#lx" that keeps the '+' and ' '
** flags, and a null one as the text "(nil)", whatever the precision.
*/
void convert_pointer(printer_t *printer, const spec_t *spec)
{
    static const radix_t POINTER = {16, "0123456789abcdef", "0x", false,
        true};
    const void *pointer = va_arg(*printer->args.list, const void *);
    integer_t number = {(uintptr_t)pointer, false, true};

    if (pointer == NULL) {
        field_text(&printer->out, spec, "(nil)", 5);
        return;
    }
    emit_integer(&printer->out, spec, &number, &POINTER);
}

static void store_count_bits(args_t *args, length_t length, intmax_t count)
{
    switch (length) {
    case LENGTH_W8:
    case LENGTH_WF8:
        *va_arg(*args->list, int8_t *) = (int8_t)count;
        return;
    case LENGTH_W16:
        *va_arg(*args->list, int16_t *) = (int16_t)count;
        return;
    case LENGTH_W32:
        *va_arg(*args->list, int32_t *) = (int32_t)count;
        return;
    case LENGTH_WF16:
        *va_arg(*args->list, int_fast16_t *) = (int_fast16_t)count;
        return;
    case LENGTH_WF32:
        *va_arg(*args->list, int_fast32_t *) = (int_fast32_t)count;
        return;
    default:
        *va_arg(*args->list, int64_t *) = (int64_t)count;
    }
}

static void store_count(args_t *args, length_t length, intmax_t count)
{
    if (length == LENGTH_NONE)
        *va_arg(*args->list, int *) = (int)count;
    if (length == LENGTH_HH)
        *va_arg(*args->list, signed char *) = (signed char)count;
    if (length == LENGTH_H)
        *va_arg(*args->list, short *) = (short)count;
    if (length == LENGTH_L)
        *va_arg(*args->list, long *) = (long)count;
    if (length == LENGTH_LL)
        *va_arg(*args->list, long long *) = (long long)count;
    if (length == LENGTH_J)
        *va_arg(*args->list, intmax_t *) = count;
    if (length == LENGTH_Z)
        *va_arg(*args->list, size_t *) = (size_t)count;
    if (length == LENGTH_T)
        *va_arg(*args->list, ptrdiff_t *) = (ptrdiff_t)count;
    if (length >= LENGTH_W8)
        store_count_bits(args, length, count);
}

/* Nothing is printed: width, precision and flags have no effect. */
void convert_count(printer_t *printer, const spec_t *spec)
{
    store_count(&printer->args, spec->length, (intmax_t)printer->out.total);
}
