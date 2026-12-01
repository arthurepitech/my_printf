/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** One behaviour per test, across conversions: return values, extreme
** values, flags, lengths, floats and failures
*/

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <unistd.h>
#include <wchar.h>
#include "helpers.h"

Test(guarantees, consecutive_calls_start_afresh, .init = cr_redirect_stdout)
{
    cr_assert_eq(my_printf("%s %d", "first", 1), 7);
    cr_assert_eq(my_printf("%s %d", "second", 2), 8);
    fflush(stdout);
    cr_assert_stdout_eq_str("first 1second 2");
}

Test(guarantees, return_value_counts_every_byte)
{
    cr_assert_eq(test_snprintf(NULL, 0, "%d", -42), 3);
    cr_assert_eq(test_snprintf(NULL, 0, "%d|", 7), 2);
    cr_assert_eq(test_snprintf(NULL, 0, "%x|", 0x2a), 3);
    cr_assert_eq(test_snprintf(NULL, 0, "%p", (void *)0x1234), 6);
    cr_assert_eq(test_snprintf(NULL, 0, "%+d", 5), 2);
    cr_assert_eq(test_snprintf(NULL, 0, "%ld|", -1L), 3);
}

Test(guarantees, most_negative_values_keep_their_digits)
{
    EXPECT("-2147483648", "%d", INT_MIN);
    EXPECT("-9223372036854775808", "%ld", LONG_MIN);
    EXPECT("-9223372036854775808", "%lld", LLONG_MIN);
}

Test(guarantees, unsigned_values_above_int_max)
{
    EXPECT("4294967295", "%u", UINT_MAX);
    EXPECT("3000000000", "%u", 3000000000u);
}

Test(guarantees, single_digits_in_every_base)
{
    EXPECT("7|f|0|0", "%o|%x|%x|%o", 7, 15, 0, 0);
}

Test(guarantees, full_width_values_in_octal_and_hex)
{
    EXPECT("37777777777|ffffffff|80000000", "%o|%x|%X", -1, -1, 0x80000000u);
}

Test(guarantees, upper_hex_has_an_upper_prefix)
{
    EXPECT("0XFF", "%#X", 255);
}

Test(guarantees, hash_flag_applies_to_its_own_conversion)
{
    EXPECT("[0xff ff]", "[%#x %x]", 255, 255);
    EXPECT("010", "%#o", 8);
}

Test(guarantees, plus_flag_signs_each_value)
{
    EXPECT("[+5 7]", "[%+d %d]", 5, 7);
    EXPECT("+0", "%+d", 0);
    EXPECT("+1.500000", "%+f", 1.5);
}

Test(guarantees, null_string_prints_null)
{
    EXPECT("(null)", "%s", (char *)NULL);
}

Test(guarantees, pointer_keeps_all_its_bits)
{
    EXPECT("0x7ffe12345678", "%p", (void *)(uintptr_t)0x7ffe12345678ULL);
}

Test(guarantees, count_is_stored_not_printed)
{
    int count = 0;

    EXPECT("abc", "abc%n", &count);
    cr_assert_eq(count, 3);
}

Test(guarantees, width_precision_and_flags)
{
    EXPECT("[   42|42   |-0042|007| 5]", "[%5d|%-5d|%05d|%.3d|% d]", 42, 42,
        -42, 7, 5);
}

Test(guarantees, star_reads_the_width_then_the_value)
{
    EXPECT("[    42|    ab]", "[%*d|%*s]", 6, 42, 6, "ab");
}

Test(guarantees, length_modifiers_narrow_and_widen)
{
    EXPECT("4464|44|42|-3", "%hd|%hhd|%zu|%td", 70000, 300, (size_t)42,
        (ptrdiff_t)-3);
}

Test(guarantees, floats_beyond_the_range_of_int)
{
    EXPECT("-1.500000", "%f", -1.5);
    EXPECT("0.050000", "%f", 0.05);
    EXPECT("10000000000.000000", "%f", 1e10);
    EXPECT("1.000000", "%f", 0.9999999);
    EXPECT("3.14", "%.2f", 3.14159);
    EXPECT("2", "%.0f", 2.5);
    EXPECT("2.000000", "%F", 2.0);
    EXPECT("inf nan", "%f %f", INFINITY, NAN);
}

Test(guarantees, scientific_shortest_and_hex_floats)
{
    EXPECT("1.234568e+04 0.0001 0x1p+0", "%e %g %a", 12345.678, 0.0001, 1.0);
}

Test(guarantees, trailing_percent_fails_inside_the_format)
{
    char buffer[8];

    cr_assert_eq(test_snprintf(buffer, sizeof(buffer), "abc%"), -1);
    cr_assert_str_eq(buffer, "abc");
}

Test(guarantees, failed_write_fails_the_call)
{
    int fds[2];

    cr_assert_eq(pipe(fds), 0);
    close(fds[1]);
    cr_assert_eq(test_dprintf(fds[1], "lost"), -1);
    close(fds[0]);
}

Test(guarantees, unknown_conversions_are_printed_and_counted)
{
    EXPECT("%y", "%y");
    EXPECT("%5y", "%5y");
}

Test(guarantees, negative_descriptor_fails)
{
    cr_assert_eq(test_dprintf(-5, "%d", 42), -1);
}

/*
** The subject forbids the C library, errno included: my_printf's own
** failures leave it alone (a failed write(2) still sets it, by itself).
*/
Test(guarantees, errno_is_left_alone)
{
    errno = 4242;
    cr_assert_eq(test_snprintf(NULL, 0, "%2147483648d", 1), -1);
    cr_assert_eq(test_snprintf(NULL, 0, "abc%"), -1);
    cr_assert_eq(test_snprintf(NULL, 0, "%lc", (wint_t)0xe9), -1);
    cr_assert_eq(errno, 4242);
}
