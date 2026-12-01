/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Unit tests of the output path
*/

#include <errno.h>
#include <limits.h>
#include <unistd.h>
#include "helpers.h"
#include "output.h"

Test(output, stores_and_terminates_a_string)
{
    char text[8] = "xxxxxxx";
    output_t out;

    output_to_string(&out, text, sizeof(text));
    output_bytes(&out, "abc", 3);
    output_repeat(&out, '-', 2);
    cr_assert_eq(output_finish(&out), 5);
    cr_assert_str_eq(text, "abc--");
}

Test(output, counts_what_does_not_fit)
{
    char text[4];
    output_t out;

    output_to_string(&out, text, sizeof(text));
    output_bytes(&out, "abcdef", 6);
    cr_assert_eq(output_finish(&out), 6);
    cr_assert_str_eq(text, "abc");
}

Test(output, measures_without_a_buffer)
{
    output_t out;

    output_to_string(&out, NULL, 0);
    output_repeat(&out, ' ', 1000);
    cr_assert_eq(output_finish(&out), 1000);
}

Test(output, fails_past_int_max)
{
    output_t out;

    output_to_string(&out, NULL, 0);
    output_repeat(&out, ' ', (size_t)INT_MAX);
    output_bytes(&out, "!", 1);
    errno = 0;
    cr_assert_eq(output_finish(&out), -1);
    cr_assert_eq(errno, EOVERFLOW);
}

Test(output, writes_everything_to_a_descriptor)
{
    int fds[2];
    char text[9000];
    output_t out;

    cr_assert_eq(pipe(fds), 0);
    output_to_fd(&out, fds[1], OUTPUT_BLOCK_PRINTF);
    output_repeat(&out, 'a', 5000);
    output_bytes(&out, "end", 3);
    cr_assert_eq(output_finish(&out), 5003);
    close(fds[1]);
    cr_assert_eq(read_pipe(fds[0], text, sizeof(text)), 5003);
    cr_assert_str_eq(text + 5000, "end");
    close(fds[0]);
}

Test(output, keeps_complete_blocks_on_failure)
{
    int fds[2];
    char text[1024];
    output_t out;

    cr_assert_eq(pipe(fds), 0);
    output_to_fd(&out, fds[1], OUTPUT_BLOCK_PRINTF);
    output_repeat(&out, 'a', 300);
    output_fail(&out, EINVAL);
    errno = 0;
    cr_assert_eq(output_finish(&out), -1);
    cr_assert_eq(errno, EINVAL);
    close(fds[1]);
    cr_assert_eq(read_pipe(fds[0], text, sizeof(text)), 256);
    close(fds[0]);
}

Test(output, reports_a_write_error)
{
    output_t out;

    output_to_fd(&out, -5, OUTPUT_BLOCK_PRINTF);
    output_bytes(&out, "lost", 4);
    errno = 0;
    cr_assert_eq(output_finish(&out), -1);
    cr_assert_eq(errno, EBADF);
}
