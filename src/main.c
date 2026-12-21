#include <gb/gb.h>
#include <gb/cgb.h>
#include "gfx.h"
#include "menu.h"
#include "play.h"
#include "progress.h"
#include "puzzle.h"
#include "rng.h"
#include "stages.h"

static Progress progress;

static void run_stages(void)
{
    static char title[16] = "STAGE 1-1";
    PlayConfig cfg;
    uint16_t moves;
    uint8_t stage = 0;
    for (;;) {
        stage = stage_select(&progress, stage);
        if (stage == MENU_BACK) {
            return;
        }
        title[6] = '1' + stage / STAGES_PER_WORLD;
        title[8] = '1' + stage % STAGES_PER_WORLD;
        if (stage % STAGES_PER_WORLD == STAGES_PER_WORLD - 1) {
            title[9] = ' ';
            title[10] = 'B';
            title[11] = 'O';
            title[12] = 'S';
            title[13] = 'S';
            title[14] = 0;
        } else {
            title[9] = 0;
        }
        cfg.title = title;
        stage_load(&cfg.start, stage);
        cfg.min_moves = stage_min_moves[stage];
        cfg.allow_undo = 1;
        cfg.move_limit = 0;
        if (play_run(&cfg, &moves) == PLAY_CLEAR) {
            progress_clear(&progress, stage, moves <= cfg.min_moves);
            /* 次の面へカーソルを進める（次のワールドが開いていなければそのまま） */
            if (stage + 1 != STAGE_COUNT &&
                progress_world_open(&progress, (stage + 1) / STAGES_PER_WORLD)) {
                stage++;
            }
        }
    }
}

/* 練習用: 大きさごとの最短手数の範囲（エンドレスの PR で置き換える） */
static const uint8_t range_lo[BOARD_MAX_N + 1] = {0, 0, 0, 2, 3, 5, 7};
static const uint8_t range_hi[BOARD_MAX_N + 1] = {0, 0, 0, 4, 6, 8, 10};
static const char *const free_titles[BOARD_MAX_N + 1] = {"", "", "", "FREE 3X3", "FREE 4X4", "FREE 5X5", "FREE 6X6"};

static void run_free(void)
{
    PlayConfig cfg;
    uint16_t moves;
    uint8_t n = BOARD_MIN_N;
    for (;;) {
        rng_seed(rng_next() ^ sys_time);
        cfg.title = free_titles[n];
        cfg.min_moves = puzzle_generate(&cfg.start, n, range_lo[n], range_hi[n]);
        cfg.allow_undo = 1;
        cfg.move_limit = 0;
        if (play_run(&cfg, &moves) == PLAY_QUIT) {
            if (n == BOARD_MAX_N) {
                return;
            }
            n++;
        }
    }
}

void main(void)
{
    static const char *const modes[] = {"STAGE", "FREE"};
    uint8_t mode = 0;

    cpu_fast();
    gfx_init();
    rng_seed(DIV_REG);
    progress_init(&progress);

    for (;;) {
        mode = menu_choose("LIGHTS PUZZLE", modes, 2, mode, 0);
        if (mode == 0) {
            run_stages();
        } else {
            run_free();
        }
    }
}
