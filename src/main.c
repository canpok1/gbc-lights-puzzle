#include <gb/gb.h>
#include <gb/cgb.h>
#include "gfx.h"
#include "play.h"
#include "puzzle.h"
#include "rng.h"

/* 練習用: 大きさごとの最短手数の範囲 */
static const uint8_t range_lo[BOARD_MAX_N + 1] = {0, 0, 0, 2, 3, 5, 7};
static const uint8_t range_hi[BOARD_MAX_N + 1] = {0, 0, 0, 4, 6, 8, 10};
static const char *const titles[BOARD_MAX_N + 1] = {"", "", "", "FREE 3X3", "FREE 4X4", "FREE 5X5", "FREE 6X6"};

void main(void)
{
    PlayConfig cfg;
    uint16_t moves;
    uint8_t n = BOARD_MIN_N;

    cpu_fast();
    gfx_init();
    rng_seed(DIV_REG);

    for (;;) {
        rng_seed(rng_next() ^ sys_time);
        cfg.title = titles[n];
        cfg.min_moves = puzzle_generate(&cfg.start, n, range_lo[n], range_hi[n]);
        cfg.allow_undo = 1;
        cfg.move_limit = 0;
        if (play_run(&cfg, &moves) == PLAY_QUIT) {
            n = n == BOARD_MAX_N ? BOARD_MIN_N : n + 1;
        }
    }
}
