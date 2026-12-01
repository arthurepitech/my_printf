/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Unit tests of the public functions
*/

#include <errno.h>
#include <unistd.h>
#include "helpers.h"

static int forward(char *buffer, size_t size, const char *format, ...)
{
    va_list args;
    int result = 0;

    va_start(args, format);
    result = my_vsnprintf(buffer, size, format, args);
    va_end(args);
    return result;
}

Test(api, printf_writes_to_stdout, .init = cr_redirect_stdout)
{
    cr_assert_eq(my_printf("%s=%d\n", "answer", 42), 10);
    fflush(stdout);
    cr_assert_stdout_eq_str("answer=42\n");
}

Test(api, dprintf_writes_to_a_descriptor)
{
    int fds[2];
    char text[64];

    cr_assert_eq(pipe(fds), 0);
    cr_assert_eq(my_dprintf(fds[1], "[%5.1f]", 2.25), 7);
    close(fds[1]);
    read_pipe(fds[0], text, sizeof(text));
    cr_assert_str_eq(text, "[  2.2]");
    close(fds[0]);
}

Test(api, vsnprintf_takes_a_va_list)
{
    char buffer[16];

    cr_assert_eq(forward(buffer, sizeof(buffer), "%c%c%d", 'o', 'k', 1), 3);
    cr_assert_str_eq(buffer, "ok1");
}

Test(api, snprintf_truncates_and_counts)
{
    char buffer[5] = "zzzz";

    cr_assert_eq(my_snprintf(buffer, sizeof(buffer), "%s", "abcdefgh"), 8);
    cr_assert_str_eq(buffer, "abcd");
}

Test(api, null_format_is_einval)
{
    char buffer[4];
    const char *format = NULL;

    errno = 0;
    cr_assert_eq(my_snprintf(buffer, sizeof(buffer), format), -1);
    cr_assert_eq(errno, EINVAL);
}

Test(api, failing_printf_keeps_complete_blocks)
{
    int fds[2];
    char text[512];
    char format[300];

    memset(format, 'x', 299);
    format[298] = '%';
    format[299] = '\0';
    cr_assert_eq(pipe(fds), 0);
    cr_assert_eq(my_dprintf(fds[1], format), -1);
    close(fds[1]);
    cr_assert_eq(read_pipe(fds[0], text, sizeof(text)), 0);
    close(fds[0]);
}
