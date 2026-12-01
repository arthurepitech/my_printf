/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Shared helpers of the unit tests
*/

#include <unistd.h>
#include "helpers.h"

size_t read_pipe(int fd, char *buffer, size_t size)
{
    size_t done = 0;
    ssize_t got = 0;

    while (done + 1 < size && (got = read(fd, buffer + done,
        size - 1 - done)) > 0)
        done += (size_t)got;
    buffer[done] = '\0';
    return done;
}
