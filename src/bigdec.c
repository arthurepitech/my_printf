/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Builds the exact decimal value of significand * 2^exponent
*/

#include "bigdec.h"

/* Divides the 128 bit number held in four 32 bit words, in place. */
static uint32_t divide_words(uint32_t *words, uint32_t divisor)
{
    uint64_t remainder = 0;
    uint64_t current = 0;

    for (int i = 0; i < 4; i++) {
        current = remainder << 32 | words[i];
        words[i] = (uint32_t)(current / divisor);
        remainder = current % divisor;
    }
    return (uint32_t)remainder;
}

/* The significand in base 10^9, least significant group first. */
static int split_significand(const float_value_t *value, uint32_t *groups)
{
    uint32_t words[4] = {
        (uint32_t)(value->high >> 32), (uint32_t)value->high,
        (uint32_t)(value->low >> 32), (uint32_t)value->low
    };
    int count = 0;

    do {
        groups[count] = divide_words(words, BIGDEC_BASE);
        count++;
    } while ((words[0] | words[1] | words[2] | words[3]) != 0);
    return count;
}

/* Times factor (at most 5^13): the carry adds groups in front. */
static void multiply_pass(bigdec_t *number, uint32_t factor)
{
    uint64_t carry = 0;
    uint64_t current = 0;

    for (int i = number->tail - 1; i >= number->head; i--) {
        current = (uint64_t)number->limbs[i] * factor + carry;
        number->limbs[i] = (uint32_t)(current % BIGDEC_BASE);
        carry = current / BIGDEC_BASE;
    }
    while (carry != 0) {
        number->head--;
        number->limbs[number->head] = (uint32_t)(carry % BIGDEC_BASE);
        carry /= BIGDEC_BASE;
    }
}

static uint32_t power(uint32_t base, int exponent)
{
    uint32_t result = 1;

    for (int i = 0; i < exponent; i++)
        result *= base;
    return result;
}

/*
** m / 2^n is m * 5^n / 10^n: the integer m * 5^n, then a decimal point
** n digits from the right. A few more zeros (pad) put the point between
** two groups, and zero groups are added in front down to the units.
*/
static void divide_by_power_of_two(bigdec_t *number, int decimals)
{
    int pad = (BIGDEC_GROUP - decimals % BIGDEC_GROUP) % BIGDEC_GROUP;

    for (int left = decimals; left > 0; left -= 13)
        multiply_pass(number, power(5, left < 13 ? left : 13));
    if (pad > 0)
        multiply_pass(number, power(10, pad));
    number->point = number->tail - (decimals + pad) / BIGDEC_GROUP;
    while (number->head > number->point - 1) {
        number->head--;
        number->limbs[number->head] = 0;
    }
}

/*
** The significand goes at the end of the array: every step multiplies,
** so the number only grows towards the front.
*/
void bigdec_init(bigdec_t *number, const float_value_t *value)
{
    uint32_t groups[5];
    int count = split_significand(value, groups);
    int exponent = float_is_zero(value) ? 0 : value->exponent;

    number->tail = BIGDEC_LIMBS;
    number->head = BIGDEC_LIMBS - count;
    number->point = BIGDEC_LIMBS;
    for (int i = 0; i < count; i++)
        number->limbs[BIGDEC_LIMBS - 1 - i] = groups[i];
    for (; exponent >= 29; exponent -= 29)
        multiply_pass(number, 1u << 29);
    if (exponent > 0)
        multiply_pass(number, 1u << exponent);
    if (exponent < 0)
        divide_by_power_of_two(number, -exponent);
}
