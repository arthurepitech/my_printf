/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** Reads digits of the exact expansion and rounds it, half to even
*/

#include "bigdec.h"

static const uint32_t POWERS_OF_TEN[BIGDEC_GROUP + 1] = {
    1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000,
    1000000000
};

/* The group holding position, and the digit's power of ten inside it. */
static int locate(const bigdec_t *number, int position, int *within)
{
    int group = position >= 0 ? position / BIGDEC_GROUP
        : -((BIGDEC_GROUP - 1 - position) / BIGDEC_GROUP);

    *within = position - group * BIGDEC_GROUP;
    return number->point - 1 - group;
}

int bigdec_digit(const bigdec_t *number, int position)
{
    int within = 0;
    int index = locate(number, position, &within);

    if (index < number->head || index >= number->tail)
        return 0;
    return (int)(number->limbs[index] / POWERS_OF_TEN[within] % 10);
}

/* Position of the first nonzero digit; 0 when the number is zero. */
int bigdec_top(const bigdec_t *number)
{
    int index = number->head;
    int digits = 1;

    while (index < number->tail && number->limbs[index] == 0)
        index++;
    if (index == number->tail)
        return 0;
    while (digits < BIGDEC_GROUP
        && number->limbs[index] >= POWERS_OF_TEN[digits])
        digits++;
    return (number->point - 1 - index) * BIGDEC_GROUP + digits - 1;
}

bool bigdec_is_zero(const bigdec_t *number)
{
    for (int i = number->head; i < number->tail; i++) {
        if (number->limbs[i] != 0)
            return false;
    }
    return true;
}

/* True when every digit below position is zero. */
static bool rest_is_zero(const bigdec_t *number, int position)
{
    int within = 0;
    int index = locate(number, position, &within);
    int first = index + 1 > number->head ? index + 1 : number->head;

    if (index >= number->head && index < number->tail
        && number->limbs[index] % POWERS_OF_TEN[within] != 0)
        return false;
    for (int i = first; i < number->tail; i++) {
        if (number->limbs[i] != 0)
            return false;
    }
    return true;
}

static void add_at(bigdec_t *number, int index, uint32_t amount)
{
    number->limbs[index] += amount;
    while (number->limbs[index] >= BIGDEC_BASE) {
        number->limbs[index] -= BIGDEC_BASE;
        index--;
        if (index < number->head) {
            number->head = index;
            number->limbs[index] = 0;
        }
        number->limbs[index]++;
    }
}

/*
** Keeps the digits at position and above. The dropped part rounds up when
** it is more than half a unit of position, or exactly half and the last
** kept digit is odd: round to nearest, ties to even, as glibc does in the
** default rounding mode. When position is above every stored group (0.004
** rounded to units), all of them go: the number is 0, or 10^position.
*/
void bigdec_round(bigdec_t *number, int position)
{
    int within = 0;
    int index = locate(number, position, &within);
    int next = bigdec_digit(number, position - 1);
    bool up = next > 5 || (next == 5 && (!rest_is_zero(number, position - 1)
        || bigdec_digit(number, position) % 2 == 1));

    if (index >= number->tail)
        return;
    if (index < number->head) {
        number->head = index;
        number->limbs[index] = 0;
    }
    number->limbs[index] -= number->limbs[index] % POWERS_OF_TEN[within];
    number->tail = index + 1;
    if (up)
        add_at(number, index, POWERS_OF_TEN[within]);
}
