#ifndef STAGES_H
#define STAGES_H

#include <stdint.h>
#include "board.h"
#include "progress.h"

/* ワールド w（0〜3）の盤の1辺は w + 3。 */
#define STAGE_N(stage) ((uint8_t)((stage) / STAGES_PER_WORLD + BOARD_MIN_N))

/* 面ごとの最短手数（src/stage_table.c。tools/gen_stages.c がこの手数の面を作る）。 */
extern const uint8_t stage_min_moves[STAGE_COUNT];
/* 面ごとの盤（src/stages_data.c。tools/gen_stages.c が作る）。 */
extern const uint8_t stage_cells[STAGE_COUNT][BOARD_MAX_CELLS];

/* 面 stage（0〜23）の最初の盤を b に書く。 */
void stage_load(Board *b, uint8_t stage);

#endif
