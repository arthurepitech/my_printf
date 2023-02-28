/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Why a call fails, shared by the parser and the output path
*/

#ifndef FAILURE_H_
    #define FAILURE_H_

/*
** glibc would set errno (EOVERFLOW, EINVAL, EILSEQ or the error of write);
** the subject forbids the C library, errno included, so my_printf only
** returns -1.
*/
typedef enum failure_e {
    FAILURE_NONE,
    FAILURE_OVERFLOW,
    FAILURE_INVALID,
    FAILURE_ENCODING,
    FAILURE_WRITE
} failure_t;

#endif /* !FAILURE_H_ */
