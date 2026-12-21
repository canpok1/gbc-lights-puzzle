#include <gb/gb.h>
#include <gb/cgb.h>
#include "gfx.h"
#include "input.h"
#include "levels.h"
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

static uint16_t endless_records[RECORD_COUNT];
static uint16_t challenge_records[RECORD_COUNT];

/* buf の pos 文字目から value を書き、終わりに 0 を置く。 */
static void put_number(char *buf, uint8_t pos, uint16_t value)
{
    char tmp[5];
    uint8_t len = 0;
    do {
        tmp[len++] = '0' + (char)(value % 10);
        value /= 10;
    } while (value != 0);
    while (len != 0) {
        buf[pos++] = tmp[--len];
    }
    buf[pos] = 0;
}

static void show_result(const char *mode, uint16_t cleared, const uint16_t *records, uint8_t rank)
{
    uint8_t i;
    gfx_clear();
    gfx_text(1, 1, mode, PAL_ACCENT);
    gfx_text(5, 4, "GAME OVER", PAL_TEXT);
    gfx_text(3, 7, "CLEARED", PAL_TEXT);
    gfx_number(12, 7, cleared, 4, PAL_ACCENT);
    if (rank != RECORD_NONE) {
        gfx_text(4, 9, "NEW RECORD!", PAL_ACCENT);
    }
    gfx_text(3, 11, "RECORDS", PAL_TEXT);
    for (i = 0; i != RECORD_COUNT; i++) {
        uint8_t pal = i == rank ? PAL_ACCENT : PAL_TEXT;
        gfx_number(4, 12 + i, i + 1, 1, pal);
        gfx_text(5, 12 + i, ".", pal);
        gfx_number(12, 12 + i, records[i], 4, pal);
    }
    gfx_text(0, 17, "A:OK", PAL_TEXT);
    input_reset();
    while ((input_update() & J_A) == 0) {
        wait_vbl_done();
    }
}

/* エンドレス（challenge = 0）と最短チャレンジ（challenge = 1）。
   エンドレスは最短の3倍の手数、最短チャレンジは最短手数を使い切って揃わなければ終わる。 */
static void run_endless(uint8_t challenge)
{
    static char title[16];
    const char *name = challenge ? "CHALLENGE" : "ENDLESS";
    uint16_t *records = challenge ? challenge_records : endless_records;
    PlayConfig cfg;
    Level level;
    uint16_t moves;
    uint16_t number = 1;
    uint8_t i, result;

    for (i = 0; name[i] != 0; i++) {
        title[i] = name[i];
    }
    title[i] = ' ';
    rng_seed(rng_next() ^ sys_time);
    for (;;) {
        put_number(title, i + 1, number);
        level_for(number, &level);
        cfg.title = title;
        cfg.min_moves = puzzle_generate(&cfg.start, level.n, level.lo, level.hi);
        cfg.allow_undo = !challenge;
        cfg.move_limit = challenge ? cfg.min_moves : cfg.min_moves * 3;
        result = play_run(&cfg, &moves);
        if (result == PLAY_CLEAR && (!challenge || moves == cfg.min_moves)) {
            number++;
            continue;
        }
        break;
    }
    show_result(name, number - 1, records, records_add(records, number - 1));
}

void main(void)
{
    static const char *const modes[] = {"STAGE", "ENDLESS", "CHALLENGE"};
    uint8_t mode = 0;

    cpu_fast();
    gfx_init();
    rng_seed(DIV_REG);
    progress_init(&progress);

    for (;;) {
        mode = menu_choose("LIGHTS PUZZLE", modes, 3, mode, 0);
        if (mode == 0) {
            run_stages();
        } else {
            run_endless(mode == 2);
        }
    }
}
