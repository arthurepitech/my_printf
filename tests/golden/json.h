/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** JSON writing shared by the glibc recorder and the native recording
*/

#ifndef JSON_H_
    #define JSON_H_

    #include "golden.h"

void json_bytes(const unsigned char *bytes, size_t length);
void json_snprintf(const capture_t *capture);
void json_descriptor(const capture_t *capture);
void json_machine(void);

#endif /* !JSON_H_ */
