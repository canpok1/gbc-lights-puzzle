#include "levels.h"

void level_for(uint16_t number, Level *out)
{
    if (number <= 5) {
        out->n = 3;
        out->lo = 2;
        out->hi = 4;
    } else if (number <= 15) {
        out->n = 4;
        out->lo = 3;
        out->hi = 6;
    } else if (number <= 30) {
        out->n = 5;
        out->lo = 5;
        out->hi = 8;
    } else {
        out->n = 6;
        out->lo = 7;
        out->hi = 10;
    }
}

uint8_t records_add(uint16_t *top, uint16_t value)
{
    uint8_t i, j;
    if (value == 0) {
        return RECORD_NONE;
    }
    for (i = 0; i != RECORD_COUNT; i++) {
        if (value > top[i]) {
            for (j = RECORD_COUNT - 1; j != i; j--) {
                top[j] = top[j - 1];
            }
            top[i] = value;
            return i;
        }
    }
    return RECORD_NONE;
}
