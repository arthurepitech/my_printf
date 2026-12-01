/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Unknown conversions are printed back, rebuilt the way glibc does
*/

#include <limits.h>
#include "printer.h"

static size_t append_number(char *text, size_t length, size_t number)
{
    char digits[24];
    size_t count = 0;

    do {
        digits[count] = (char)('0' + number % 10);
        number /= 10;
        count++;
    } while (number != 0);
    while (count > 0) {
        count--;
        text[length] = digits[count];
        length++;
    }
    return length;
}

/*
** Flags in glibc's fixed order. A '-' among the flags cancels '0'; the
** '-' of a negative '*' width does not.
*/
static size_t append_flags(const spec_t *spec, char *text, size_t length)
{
    static const char order[] = "#'+ -0I";
    static const unsigned int bits[] = {FLAG_HASH, FLAG_GROUP, FLAG_PLUS,
        FLAG_SPACE, FLAG_MINUS, FLAG_ZERO, FLAG_I18N};
    unsigned int flags = spec->flags;

    if (flags & FLAG_PLUS)
        flags &= ~(unsigned int)FLAG_SPACE;
    if ((flags & FLAG_MINUS) && !(flags & FLAG_STAR_LEFT))
        flags &= ~(unsigned int)FLAG_ZERO;
    for (size_t i = 0; order[i] != '\0'; i++) {
        if (flags & bits[i]) {
            text[length] = order[i];
            length++;
        }
    }
    return length;
}

/*
** glibc keeps a '*' width in an int: INT_MIN stays negative once negated,
** and is then printed as an unsigned long.
*/
static size_t shown_width(size_t width)
{
    if (width == (size_t)INT_MAX + 1)
        return (size_t)(unsigned long)INT_MIN;
    return width;
}

/*
** "%-05.3y" prints "%-5.3y": the length modifier is dropped and a '*'
** width shows its value. An unfinished specification has no letter.
*/
void convert_unknown(printer_t *printer, const spec_t *spec)
{
    char text[64];
    size_t length = 0;

    text[0] = '%';
    length = append_flags(spec, text, 1);
    if (spec->width != 0)
        length = append_number(text, length, shown_width(spec->width));
    if (spec->precision != PRECISION_NONE) {
        text[length] = '.';
        length = append_number(text, length + 1, (size_t)spec->precision);
    }
    if (spec->conversion != '\0') {
        text[length] = spec->conversion;
        length++;
    }
    output_bytes(&printer->out, text, length);
}
