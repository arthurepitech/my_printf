/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** One test per bug of the 2023 version, each failing on that code
*/

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <unistd.h>
#include <wchar.h>
#include "helpers.h"

Test(regressions, state_was_allocated_too_small, .init = cr_redirect_stdout)
{
    cr_assert_eq(my_printf("%s %d", "first", 1), 7);
    cr_assert_eq(my_printf("%s %d", "second", 2), 8);
    fflush(stdout);
    cr_assert_stdout_eq_str("first 1second 2");
}

Test(regressions, return_value_counted_the_wrong_bytes)
{
    cr_assert_eq(test_snprintf(NULL, 0, "%d", -42), 3);
    cr_assert_eq(test_snprintf(NULL, 0, "%d|", 7), 2);
    cr_assert_eq(test_snprintf(NULL, 0, "%x|", 0x2a), 3);
    cr_assert_eq(test_snprintf(NULL, 0, "%p", (void *)0x1234), 6);
    cr_assert_eq(test_snprintf(NULL, 0, "%+d", 5), 2);
    cr_assert_eq(test_snprintf(NULL, 0, "%ld|", -1L), 3);
}

Test(regressions, most_negative_values_printed_minus_zero)
{
    EXPECT("-2147483648", "%d", INT_MIN);
    EXPECT("-9223372036854775808", "%ld", LONG_MIN);
    EXPECT("-9223372036854775808", "%lld", LLONG_MIN);
}

Test(regressions, unsigned_values_printed_as_signed)
{
    EXPECT("4294967295", "%u", UINT_MAX);
    EXPECT("3000000000", "%u", 3000000000u);
}

Test(regressions, last_digit_of_small_values_was_lost)
{
    EXPECT("7|f|0|0", "%o|%x|%x|%o", 7, 15, 0, 0);
}

Test(regressions, large_values_printed_nothing)
{
    EXPECT("37777777777|ffffffff|80000000", "%o|%x|%X", -1, -1, 0x80000000u);
}

Test(regressions, upper_hex_prefix_was_lower)
{
    EXPECT("0XFF", "%#X", 255);
}

Test(regressions, hash_flag_stuck_and_printed_twice)
{
    EXPECT("[0xff ff]", "[%#x %x]", 255, 255);
    EXPECT("010", "%#o", 8);
}

Test(regressions, plus_flag_reused_the_first_value)
{
    EXPECT("[+5 7]", "[%+d %d]", 5, 7);
    EXPECT("+0", "%+d", 0);
    EXPECT("+1.500000", "%+f", 1.5);
}

Test(regressions, null_string_crashed)
{
    EXPECT("(null)", "%s", (char *)NULL);
}

Test(regressions, pointer_was_read_as_int)
{
    EXPECT("0x7ffe12345678", "%p", (void *)(uintptr_t)0x7ffe12345678ULL);
}

Test(regressions, count_was_printed_not_stored)
{
    int count = 0;

    EXPECT("abc", "abc%n", &count);
    cr_assert_eq(count, 3);
}

Test(regressions, width_and_precision_were_printed_literally)
{
    EXPECT("[   42|42   |-0042|007| 5]", "[%5d|%-5d|%05d|%.3d|% d]", 42, 42,
        -42, 7, 5);
}

Test(regressions, star_lost_the_value)
{
    EXPECT("[    42|    ab]", "[%*d|%*s]", 6, 42, 6, "ab");
}

Test(regressions, length_modifiers_were_missing)
{
    EXPECT("4464|44|42|-3", "%hd|%hhd|%zu|%td", 70000, 300, (size_t)42,
        (ptrdiff_t)-3);
}

Test(regressions, floats_went_through_int)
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

Test(regressions, e_g_and_a_were_missing)
{
    EXPECT("1.234568e+04 0.0001 0x1p+0", "%e %g %a", 12345.678, 0.0001, 1.0);
}

Test(regressions, trailing_percent_read_past_the_format)
{
    char buffer[8];

    cr_assert_eq(test_snprintf(buffer, sizeof(buffer), "abc%"), -1);
    cr_assert_str_eq(buffer, "abc");
}

Test(regressions, write_errors_were_ignored)
{
    int fds[2];

    cr_assert_eq(pipe(fds), 0);
    close(fds[1]);
    cr_assert_eq(test_dprintf(fds[1], "lost"), -1);
    close(fds[0]);
}

Test(regressions, unknown_conversions_were_not_counted)
{
    EXPECT("%y", "%y");
    EXPECT("%5y", "%5y");
}

Test(regressions, negative_descriptor_fails)
{
    cr_assert_eq(test_dprintf(-5, "%d", 42), -1);
}

/*
** The subject forbids the C library, errno included: my_printf's own
** failures leave it alone (a failed write(2) still sets it, by itself).
*/
Test(regressions, errno_is_left_alone)
{
    errno = 4242;
    cr_assert_eq(test_snprintf(NULL, 0, "%2147483648d", 1), -1);
    cr_assert_eq(test_snprintf(NULL, 0, "abc%"), -1);
    cr_assert_eq(test_snprintf(NULL, 0, "%lc", (wint_t)0xe9), -1);
    cr_assert_eq(errno, 4242);
}
