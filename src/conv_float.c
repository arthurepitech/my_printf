/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** f F e E g G from the exact decimal expansion
*/

#include "float_format.h"

/* Rounds to digits significant digits; returns the decimal exponent. */
static int round_significant(bigdec_t *number, int digits)
{
    if (bigdec_is_zero(number))
        return 0;
    bigdec_round(number, bigdec_top(number) - digits + 1);
    return bigdec_top(number);
}

static void plan_fixed(bigdec_t *number, const spec_t *spec, int precision,
    layout_t *layout)
{
    bigdec_round(number, -precision);
    layout->top = bigdec_top(number) > 0 ? bigdec_top(number) : 0;
    layout->bottom = -precision;
    layout->point_after = 0;
    layout->point = precision > 0 || (spec->flags & FLAG_HASH);
    layout->has_exponent = false;
}

static void plan_exponent(bigdec_t *number, const spec_t *spec,
    int precision, layout_t *layout)
{
    int exponent = round_significant(number, precision + 1);

    layout->top = exponent;
    layout->bottom = exponent - precision;
    layout->point_after = exponent;
    layout->point = precision > 0 || (spec->flags & FLAG_HASH);
    layout->has_exponent = true;
    layout->exponent = exponent;
}

/*
** g: e style when the exponent X is below -4 or at least the precision P,
** else f style with P - 1 - X decimals; trailing zeros go unless '#'.
** glibc picks f style from the exponent before rounding: when rounding
** then carries to X = P, it prints e style with no decimals ("%#g" of
** 999999.5 is "1.e+06", not "1.00000e+06").
*/
/* Without '#', %g drops the zeros that end its decimals, and the point. */
static void strip_zeros(const bigdec_t *number, const spec_t *spec,
    layout_t *layout)
{
    bool keep = (spec->flags & FLAG_HASH) != 0;

    while (!keep && layout->bottom < layout->point_after
        && bigdec_digit(number, layout->bottom) == 0)
        layout->bottom++;
    layout->point = layout->bottom < layout->point_after || keep;
}

static void plan_general(bigdec_t *number, const spec_t *spec,
    layout_t *layout)
{
    int precision = spec->precision < 0 ? 6 : spec->precision;
    int before = bigdec_top(number);
    int exponent = 0;

    if (precision == 0)
        precision = 1;
    exponent = round_significant(number, precision);
    layout->has_exponent = exponent < -4 || exponent >= precision;
    layout->exponent = exponent;
    layout->top = !layout->has_exponent && exponent < 0 ? 0 : exponent;
    layout->bottom = exponent - precision + 1;
    layout->point_after = layout->has_exponent ? exponent : 0;
    if (before == precision - 1 && exponent == precision)
        layout->bottom = exponent;
    strip_zeros(number, spec, layout);
}

static void plan(bigdec_t *number, const spec_t *spec, layout_t *layout)
{
    int precision = spec->precision < 0 ? 6 : spec->precision;

    if (spec->conversion == 'f' || spec->conversion == 'F')
        plan_fixed(number, spec, precision, layout);
    else if (spec->conversion == 'e' || spec->conversion == 'E')
        plan_exponent(number, spec, precision, layout);
    else
        plan_general(number, spec, layout);
}

static size_t layout_length(const layout_t *layout)
{
    size_t length = (size_t)(layout->top - layout->bottom + 1);
    int magnitude = layout->exponent < 0 ? -layout->exponent
        : layout->exponent;

    length += layout->point ? 1 : 0;
    if (!layout->has_exponent)
        return length;
    length += 4;
    for (; magnitude >= 100; magnitude /= 10)
        length++;
    return length;
}

/*
** With 'I', zero padding is made of digits too: it disappears. In glibc's
** second parser, a '0' flag left justified by a negative '*' width keeps
** its zeros and puts them after the number ("1.5000000000").
*/
static void emit_decimal(output_t *out, const spec_t *spec,
    const float_value_t *value, bool zeros_after)
{
    bigdec_t number;
    layout_t layout;
    char sign[1];
    field_t field = {sign, 0, 0, false};
    spec_t shown = *spec;

    bigdec_init(&number, value);
    plan(&number, spec, &layout);
    layout.hide_digits = (spec->flags & FLAG_I18N) != 0;
    field.prefix_length = sign_prefix(spec, value->negative, sign);
    field.length = field.prefix_length + layout_length(&layout);
    field.zero_fill = (spec->flags & FLAG_ZERO) && !(spec->flags & FLAG_MINUS);
    if ((layout.hide_digits && field.zero_fill) || zeros_after)
        shown.width = 0;
    field_open(out, &shown, &field);
    float_emit_digits(out, spec, &number, &layout);
    field_close(out, &shown, field.length);
    if (zeros_after && !layout.hide_digits && spec->width > field.length)
        output_repeat(out, '0', spec->width - field.length);
}

bool float_zeros_after(const printer_t *printer, const spec_t *spec)
{
    return printer->lenient && (spec->flags & FLAG_STAR_LEFT)
        && (spec->flags & FLAG_ZERO);
}

void convert_float(printer_t *printer, const spec_t *spec)
{
    float_value_t value;

    float_fetch(&printer->args, spec, &value);
    if (value.kind == FLOAT_FINITE)
        emit_decimal(&printer->out, spec, &value,
            float_zeros_after(printer, spec));
    else
        float_emit_special(&printer->out, spec, &value);
}
