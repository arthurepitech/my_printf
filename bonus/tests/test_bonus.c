/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Unit tests of the bonus: %b, %B, %S, %C, my_dprintf, my_snprintf
*/

#include <criterion/criterion.h>
#include <limits.h>
#include <string.h>
#include <unistd.h>
#include <wchar.h>
#include "my_printf_bonus.h"

#define EXPECT(expected, ...) \
    do { \
        char buffer_[256]; \
        int length_ = my_snprintf(buffer_, sizeof(buffer_), __VA_ARGS__); \
        cr_assert_str_eq(buffer_, expected); \
        cr_assert_eq(length_, (int)strlen(expected)); \
    } while (0)

Test(bonus, binary_like_glibc)
{
    EXPECT("[101|0b101|0B101]", "[%b|%#b|%#B]", 5, 5, 5);
    EXPECT("[0b00000101|0]", "[%#010b|%#b]", 5, 0);
    EXPECT("11111111111111111111111111111111", "%b", UINT_MAX);
    EXPECT("1", "%hhb", 257);
}

Test(bonus, upper_s_and_c_are_wide_like_glibc)
{
    EXPECT("[  xy|z  ]", "[%4S|%-3C]", L"xy", (wint_t)'z');
    cr_assert_eq(my_snprintf(NULL, 0, "%S", L"café"), -1);
}

Test(bonus, snprintf_truncates_and_counts)
{
    char buffer[5] = "zzzz";

    cr_assert_eq(my_snprintf(buffer, sizeof(buffer), "%s", "abcdefgh"), 8);
    cr_assert_str_eq(buffer, "abcd");
    cr_assert_eq(my_snprintf(NULL, 0, "%d apples", 12), 9);
}

Test(bonus, dprintf_writes_to_a_descriptor)
{
    int fds[2];
    char text[64] = "";

    cr_assert_eq(pipe(fds), 0);
    cr_assert_eq(my_dprintf(fds[1], "[%5.1f|%b]", 2.25, 2), 10);
    close(fds[1]);
    cr_assert_eq(read(fds[0], text, sizeof(text) - 1), 10);
    cr_assert_str_eq(text, "[  2.2|10]");
    close(fds[0]);
    cr_assert_eq(my_dprintf(-1, "lost"), -1);
}
