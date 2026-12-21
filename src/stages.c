#include "stages.h"

void stage_load(Board *b, uint8_t stage)
{
    uint8_t i;
    const uint8_t *src = stage_cells[stage];
    b->n = STAGE_N(stage);
    for (i = 0; i != BOARD_MAX_CELLS; i++) {
        b->cell[i] = src[i];
    }
}
