/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Splits IEEE 754 numbers (and the x87 80 bit format) from their bits
*/

#include <float.h>
#include "float_value.h"

#if !defined(__BYTE_ORDER__) || __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
    #error "the floating point decoder reads little endian bytes"
#endif
#if LDBL_MANT_DIG != 53 && LDBL_MANT_DIG != 64 && LDBL_MANT_DIG != 113
    #error "unsupported long double format"
#endif

typedef union double_bits_u {
    double number;
    uint64_t bits;
} double_bits_t;

typedef union long_double_bytes_u {
    long double number;
    unsigned char bytes[sizeof(long double)];
} long_double_bytes_t;

static float_kind_t classify(bool exponent_all_ones, bool fraction_set)
{
    if (!exponent_all_ones)
        return FLOAT_FINITE;
    return fraction_set ? FLOAT_NAN : FLOAT_INFINITE;
}

void float_from_double(double number, float_value_t *value)
{
    double_bits_t raw = {number};
    int field = (int)(raw.bits >> 52 & 0x7ff);
    uint64_t fraction = raw.bits & (((uint64_t)1 << 52) - 1);

    value->negative = raw.bits >> 63 != 0;
    value->kind = classify(field == 0x7ff, fraction != 0);
    value->high = 0;
    value->low = field == 0 ? fraction : fraction | (uint64_t)1 << 52;
    value->exponent = (field == 0 ? 1 : field) - 1075;
    value->fraction_bits = 52;
}

#if LDBL_MANT_DIG != 53

static uint64_t read_little_endian(const unsigned char *bytes)
{
    uint64_t value = 0;

    for (int i = 7; i >= 0; i--)
        value = value << 8 | bytes[i];
    return value;
}

#endif
#if LDBL_MANT_DIG == 64

/* The x87 format stores its leading bit: no implicit 1 to add. */
static void from_x87(const unsigned char *bytes, float_value_t *value)
{
    uint64_t mantissa = read_little_endian(bytes);
    int top = bytes[8] | bytes[9] << 8;
    int field = top & 0x7fff;

    value->negative = top >> 15 != 0;
    value->kind = classify(field == 0x7fff, mantissa << 1 != 0);
    value->high = 0;
    value->low = mantissa;
    value->exponent = (field == 0 ? 1 : field) - 16383 - 63;
    value->fraction_bits = 60;
}

#elif LDBL_MANT_DIG == 113

static void from_quad(const unsigned char *bytes, float_value_t *value)
{
    uint64_t low = read_little_endian(bytes);
    uint64_t high = read_little_endian(bytes + 8);
    int field = (int)(high >> 48 & 0x7fff);
    uint64_t fraction = high & (((uint64_t)1 << 48) - 1);

    value->negative = high >> 63 != 0;
    value->kind = classify(field == 0x7fff, (fraction | low) != 0);
    value->high = field == 0 ? fraction : fraction | (uint64_t)1 << 48;
    value->low = low;
    value->exponent = (field == 0 ? 1 : field) - 16383 - 112;
    value->fraction_bits = 112;
}

#endif

void float_from_long_double(long double number, float_value_t *value)
{
    long_double_bytes_t raw;

    raw.number = number;
#if LDBL_MANT_DIG == 64
    from_x87(raw.bytes, value);
#elif LDBL_MANT_DIG == 113
    from_quad(raw.bytes, value);
#else
    (void)raw;
    float_from_double((double)number, value);
#endif
}

/* glibc reads a long double for ll, L and q, a double otherwise. */
void float_fetch(args_t *args, const spec_t *spec, float_value_t *value)
{
    if (spec_is_long_double(spec))
        float_from_long_double(va_arg(*args->list, long double), value);
    else
        float_from_double(va_arg(*args->list, double), value);
}

bool float_is_zero(const float_value_t *value)
{
    return value->high == 0 && value->low == 0;
}
