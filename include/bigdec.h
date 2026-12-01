/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Exact decimal expansion of a binary floating point number
*/

#ifndef BIGDEC_H_
    #define BIGDEC_H_

    #include <float.h>
    #include <stdbool.h>
    #include <stdint.h>
    #include "float_value.h"

    #define BIGDEC_BASE 1000000000u
    #define BIGDEC_GROUP 9

/*
** Every binary fraction has a finite decimal expansion: m / 2^n has n
** decimals. The smallest long double, 2^(LDBL_MIN_EXP - LDBL_MANT_DIG),
** needs about (LDBL_MANT_DIG - LDBL_MIN_EXP) / 9 groups after the point,
** more than the largest needs before it (about LDBL_MAX_10_EXP / 9).
*/
    #define BIGDEC_LIMBS ((LDBL_MANT_DIG - LDBL_MIN_EXP) / BIGDEC_GROUP + 8)

/*
** Base 10^9 digits, most significant first: limbs[head] to limbs[tail - 1];
** groups outside that range read as zeros. limbs[point - 1] holds the
** units, limbs[point] the first 9 decimals.
** A position p names the digit worth 10^p: 0 for units, -1 for tenths.
*/
typedef struct bigdec_s {
    uint32_t limbs[BIGDEC_LIMBS];
    int head;
    int tail;
    int point;
} bigdec_t;

void bigdec_init(bigdec_t *number, const float_value_t *value);
int bigdec_digit(const bigdec_t *number, int position);
int bigdec_top(const bigdec_t *number);
bool bigdec_is_zero(const bigdec_t *number);
void bigdec_round(bigdec_t *number, int position);

#endif /* !BIGDEC_H_ */
