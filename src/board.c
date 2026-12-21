#include "board.h"

void board_fill(Board *b, uint8_t n, uint8_t color)
{
    uint8_t i;
    b->n = n;
    for (i = 0; i != BOARD_MAX_CELLS; i++) {
        b->cell[i] = color;
    }
}

static void advance(Board *b, uint8_t i, uint8_t times)
{
    uint8_t c = b->cell[i] + times;
    if (c >= COLOR_COUNT) {
        c -= COLOR_COUNT;
    }
    b->cell[i] = c;
}

void board_press(Board *b, uint8_t x, uint8_t y, uint8_t times)
{
    uint8_t n = b->n;
    uint8_t i = y * n + x;
    advance(b, i, times);
    if (x != 0) {
        advance(b, i - 1, times);
    }
    if (x + 1 != n) {
        advance(b, i + 1, times);
    }
    if (y != 0) {
        advance(b, i - n, times);
    }
    if (y + 1 != n) {
        advance(b, i + n, times);
    }
}

uint8_t board_solved(const Board *b)
{
    uint8_t i;
    uint8_t count = b->n * b->n;
    for (i = 1; i != count; i++) {
        if (b->cell[i] != b->cell[0]) {
            return 0;
        }
    }
    return 1;
}

uint8_t board_equals(const Board *a, const Board *b)
{
    uint8_t i;
    uint8_t count = a->n * a->n;
    if (a->n != b->n) {
        return 0;
    }
    for (i = 0; i != count; i++) {
        if (a->cell[i] != b->cell[i]) {
            return 0;
        }
    }
    return 1;
}
