/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Unit tests of each conversion family, through my_snprintf
*/

#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <wchar.h>
#include "helpers.h"

Test(integers, signed_decimal)
{
    EXPECT("[-2147483648|2147483647]", "[%d|%i]", INT_MIN, INT_MAX);
    EXPECT("[  -42|-42  |-0042]", "[%5d|%-5d|%05d]", -42, -42, -42);
    EXPECT("[+0| 7|+7]", "[%+d|% d|%+ d]", 0, 7, 7);
    EXPECT("[007|-007]", "[%.3d|%.3d]", 7, -7);
}

Test(integers, precision_zero_and_value_zero)
{
    EXPECT("[|   |+]", "[%.0d|%3.0d|%+.0d]", 0, 0, 0);
    EXPECT("[    -005]", "[%08.3d]", -5);
}

Test(integers, length_modifiers_truncate)
{
    EXPECT("[44|-128|255]", "[%hhd|%hhd|%hhu]", 300, 128, -1);
    EXPECT("[4464|65535]", "[%hd|%hu]", 70000, -1);
    EXPECT("[-9223372036854775808]", "[%lld]", LLONG_MIN);
    EXPECT("[18446744073709551615]", "[%ju]", UINTMAX_MAX);
    EXPECT("[42|-5]", "[%zu|%td]", (size_t)42, (ptrdiff_t)-5);
    EXPECT("[44|4464|-1]", "[%w8d|%w16u|%w32d]", 300, 70000, -1);
}

Test(integers, unsigned_bases)
{
    EXPECT("[4294967295|37777777777]", "[%u|%o]", UINT_MAX, UINT_MAX);
    EXPECT("[beef|BEEF|0xbeef|0XBEEF]", "[%x|%X|%#x|%#X]", 0xbeef, 0xbeef,
        0xbeef, 0xbeef);
    EXPECT("[101|0b101|0B101]", "[%b|%#b|%#B]", 5, 5, 5);
    EXPECT("[010|0|0|]", "[%#o|%#o|%#.0o|%.0o]", 8, 0, 0, 0);
    EXPECT("[0||0x0000ff]", "[%#x|%#.0x|%#08x]", 0, 0, 255);
    EXPECT("[0100]", "[%#.3o]", 64);
    EXPECT("[5|5]", "[%+u|% u]", 5, 5);
}

Test(text, characters)
{
    char buffer[8];

    EXPECT("[A|    x|y    |    z]", "[%c|%5c|%-5c|%05c]", 'A', 'x', 'y', 'z');
    EXPECT("[A]", "[%c]", 321);
    cr_assert_eq(my_snprintf(buffer, sizeof(buffer), "[%c]", 0), 3);
    cr_assert_eq(buffer[1], '\0');
    cr_assert_eq(buffer[2], ']');
}

Test(text, strings)
{
    char unterminated[3] = {'a', 'b', 'c'};

    EXPECT("[hello|   ab|ab   ]", "[%s|%5.2s|%-5.2s]", "hello", "abc", "abc");
    EXPECT("[(null)||(null)]", "[%s|%.5s|%.6s]", (char *)NULL, (char *)NULL,
        (char *)NULL);
    EXPECT("[abc]", "[%.3s]", unterminated);
    EXPECT("[   ab]", "[%05s]", "ab");
}

Test(text, wide_characters)
{
    char buffer[16];

    EXPECT("[A|wide|ab|  xy]", "[%lc|%ls|%.2ls|%4S]", (wint_t)'A', L"wide",
        L"abc", L"xy");
    EXPECT("[caf]", "[%.3ls]", L"café");
    errno = 0;
    cr_assert_eq(my_snprintf(buffer, sizeof(buffer), "[%lc]", (wint_t)0xe9),
        -1);
    cr_assert_eq(errno, EILSEQ);
    cr_assert_str_eq(buffer, "[");
}

Test(pointers, addresses_and_nil)
{
    EXPECT("[0x1234|(nil)|   (nil)]", "[%p|%p|%8p]", (void *)0x1234,
        (void *)NULL, (void *)NULL);
    EXPECT("[0x00001234|+0x10]", "[%010p|%+p]", (void *)0x1234, (void *)0x10);
    EXPECT("[(nil)]", "[%.2p]", (void *)NULL);
}

Test(pointers, count_is_stored)
{
    int count = -1;
    signed char small = 0;
    char buffer[400];

    my_snprintf(buffer, sizeof(buffer), "abc%n", &count);
    cr_assert_eq(count, 3);
    my_snprintf(buffer, sizeof(buffer), "%300d%hhn", 1, &small);
    cr_assert_eq(small, 44);
}

Test(floats, fixed_point_rounding)
{
    EXPECT("[0|2|2|0.2|0.12]", "[%.0f|%.0f|%.0f|%.1f|%.2f]", 0.5, 1.5, 2.5,
        0.25, 0.125);
    EXPECT("[0.3|1.00|10.000]", "[%.1f|%.2f|%.3f]", 0.35, 1.005, 9.9996);
    EXPECT("[0.10000000000000000555]", "[%.20f]", 0.1);
    EXPECT("[-0.000000|-0|1.]", "[%f|%.0f|%#.0f]", -0.0, -0.4, 1.0);
}

Test(floats, exponent_and_general)
{
    EXPECT("[1.234568e+04|0.000000e+00]", "[%e|%e]", 12345.678, 0.0);
    EXPECT("[2e+01|2e+01|1.e+00]", "[%.0e|%.0e|%#.0e]", 15.0, 25.0, 1.0);
    EXPECT("[1.000000e+01|1.797693e+308]", "[%e|%e]", 9.9999996, DBL_MAX);
    EXPECT("[100000|1e+06|0.0001|1e-05]", "[%g|%g|%g|%g]", 100000.0,
        1000000.0, 0.0001, 0.00001);
    EXPECT("[1.00000|0.00000|0.5|10]", "[%#g|%#g|%.0g|%.3g]", 1.0, 0.0, 0.5,
        9.9951);
    EXPECT("[1.e+06]", "[%#g]", 999999.5);
}

Test(floats, hexadecimal)
{
    EXPECT("[0x1p+0|0x1.999999999999ap-4|-0x0p+0]", "[%a|%a|%a]", 1.0, 0.1,
        -0.0);
    EXPECT("[0x0.0000000000001p-1022]", "[%a]", 4.9406564584124654e-324);
    EXPECT("[0x2p+0|0x1p+1|0x1.0p+0|0x1.2p+0]", "[%.0a|%.0a|%.1a|%.1a]", 1.5,
        2.5, 1.03125, 1.09375);
    EXPECT("[0X1.FFP+7|0x00001p+0]", "[%A|%010a]", 255.5, 1.0);
}

Test(floats, specials)
{
    EXPECT("[inf|-INF|nan|-nan]", "[%f|%F|%e|%g]", INFINITY, -INFINITY, NAN,
        -NAN);
    EXPECT("[  inf|+nan]", "[%05f|%+.3f]", INFINITY, NAN);
}

Test(floats, long_double)
{
    EXPECT("[1.500000|2.500000]", "[%Lf|%llf]", 1.5L, 2.5L);
    EXPECT("[1.18973e+4932]", "[%Lg]", LDBL_MAX);
}

Test(floats, i18n_flag_hides_digits)
{
    EXPECT("[.|  .|-.]", "[%If|%I10f|%I010f]", 1.5, 1.5, -1.5);
    EXPECT("[0x1.8p+0]", "[%Ia]", 1.5);
}

Test(engine, second_parser_quirks)
{
    EXPECT("[1.5000000000]", "[%0*hf]", -12, 1.5);
    EXPECT("%y[0x1.8p+0]", "%y[%0*a]", -12, 1.5);
    EXPECT("[%-09y]", "[%0*y]", -9);
    EXPECT("[%-18446744071562067968y]", "[%*y]", INT_MIN);
    EXPECT("%y|abc%", "%y|abc%");
}
