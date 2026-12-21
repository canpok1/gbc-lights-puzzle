#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include "gfx.h"
#include "input.h"
#include "levels.h"
#include "menu.h"
#include "music.h"
#include "play.h"
#include "progress.h"
#include "puzzle.h"
#include "rng.h"
#include "save.h"
#include "sound.h"
#include "stages.h"

/* 版の名前は make が VERSION_NAME で渡す（引用符を付けずに渡し、ここで文字列にする） */
#ifndef VERSION_NAME
#define VERSION_NAME DEV
#endif
#define STRINGIFY_(x) #x
#define STRINGIFY(x) STRINGIFY_(x)
#define VERSION STRINGIFY(VERSION_NAME)


/* 全面クリア・星24個のお祝い。マスの列の色を回しながら、A を待つ。 */
static void celebrate(const char *message)
{
    uint8_t i, shift = 0, timer = 0;
    music_stop();
    gfx_clear();
    gfx_text(2, 3, "CONGRATULATIONS!", PAL_ACCENT);
    gfx_text((SCREEN_W - (uint8_t)strlen(message)) / 2, 9, message, PAL_TEXT);
    gfx_text(4, 14, "THANK YOU FOR", PAL_TEXT);
    gfx_text(6, 15, "PLAYING!", PAL_TEXT);
    gfx_text(0, 17, "A:OK", PAL_TEXT);
    for (i = 0; i != 8; i++) {
        gfx_cell(2 + i * 2, 6, i % COLOR_COUNT);
        gfx_cell(2 + i * 2, 11, (uint8_t)(i + 2) % COLOR_COUNT);
    }
    sound_clear();
    sound_clear();
    input_reset();
    for (;;) {
        if (timer == 0) {
            for (i = 0; i != 8; i++) {
                gfx_cell(2 + i * 2, 6, (uint8_t)(i + shift) % COLOR_COUNT);
                gfx_cell(2 + i * 2, 11, (uint8_t)(i + 2 - shift + 3) % COLOR_COUNT);
            }
            shift = shift == 2 ? 0 : shift + 1;
            timer = 15;
        }
        timer--;
        wait_vbl_done();
        if (input_update() & J_A) {
            return;
        }
    }
}

static void run_stages(void)
{
    static char title[16] = "STAGE 1-1";
    PlayConfig cfg;
    uint16_t moves;
    uint8_t stage = 0;
    uint8_t next = 0;  /* 1 なら面選びを飛ばして次の面を始める */
    for (;;) {
        if (!next) {
            stage = stage_select(&save.progress, stage);
            if (stage == MENU_BACK) {
                return;
            }
        }
        next = 0;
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
        cfg.target = NULL;
        stage_load(&cfg.start, stage);
        cfg.min_moves = stage_min_moves[stage];
        cfg.allow_undo = 1;
        cfg.move_limit = 0;
        if (play_run(&cfg, &moves) == PLAY_CLEAR) {
            uint8_t all_clear_before = progress_all_cleared(&save.progress);
            uint8_t stars_before = progress_star_count(&save.progress);
            progress_clear(&save.progress, stage, moves <= cfg.min_moves);
            save_write();
            if (!all_clear_before && progress_all_cleared(&save.progress)) {
                celebrate("ALL STAGES CLEAR!");
            }
            if (stars_before != STAGE_COUNT && progress_star_count(&save.progress) == STAGE_COUNT) {
                celebrate("ALL 24 STARS!");
            }
            /* 次の面が遊べれば、面選びに戻らずにそのまま始める */
            if (stage + 1 != STAGE_COUNT &&
                progress_world_open(&save.progress, (stage + 1) / STAGES_PER_WORLD)) {
                stage++;
                next = 1;
            }
        }
    }
}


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
    music_play(MUSIC_TITLE);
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

#define RUN_ENDLESS 0
#define RUN_CHALLENGE 1
#define RUN_PATTERN 2

/* エンドレス・最短チャレンジ・模様合わせ。面を続けて解き、クリアした面の数を記録にする。
   エンドレスと模様合わせは最短の3倍の手数、最短チャレンジは最短手数を使い切って揃わなければ終わる。 */
static void run_endless(uint8_t kind)
{
    static const char *const names[3] = {"ENDLESS", "CHALLENGE", "PATTERN"};
    static char title[16];
    static Board target;
    const char *name = names[kind];
    uint16_t *records = kind == RUN_CHALLENGE ? save.challenge : kind == RUN_PATTERN ? save.pattern : save.endless;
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
        if (kind == RUN_PATTERN) {
            cfg.min_moves = puzzle_generate_pattern(&cfg.start, &target, level.n, level.lo, level.hi);
            cfg.target = &target;
        } else {
            cfg.min_moves = puzzle_generate(&cfg.start, level.n, level.lo, level.hi);
            cfg.target = NULL;
        }
        cfg.allow_undo = kind != RUN_CHALLENGE;
        cfg.move_limit = kind == RUN_CHALLENGE ? cfg.min_moves : cfg.min_moves * 3;
        result = play_run(&cfg, &moves);
        if (result == PLAY_CLEAR && (kind != RUN_CHALLENGE || moves == cfg.min_moves)) {
            number++;
            continue;
        }
        break;
    }
    i = records_add(records, number - 1);
    if (i != RECORD_NONE) {
        save_write();
    }
    show_result(name, number - 1, records, i);
}

/* タイトル画面。START か A で戻る。押したときの時刻で乱数の種を決める。 */
static void title_screen(void)
{
    uint8_t i;
    music_play(MUSIC_TITLE);
    gfx_clear();
    for (i = 0; i != 6; i++) {
        gfx_cell(4 + i * 2, 2, i % COLOR_COUNT);
    }
    gfx_color_order(6, 5);
    gfx_text(4, 7, "LIGHTS PUZZLE", PAL_ACCENT);
    gfx_text(3, 9, "STARS", PAL_TEXT);
    gfx_number(13, 9, progress_star_count(&save.progress), 2, PAL_TEXT);
    gfx_text(15, 9, "/24", PAL_TEXT);
    gfx_text(3, 10, "ENDLESS", PAL_TEXT);
    gfx_number(13, 10, save.endless[0], 4, PAL_TEXT);
    gfx_text(3, 11, "CHALLENGE", PAL_TEXT);
    gfx_number(13, 11, save.challenge[0], 4, PAL_TEXT);
    gfx_text(3, 12, "PATTERN", PAL_TEXT);
    gfx_number(13, 12, save.pattern[0], 4, PAL_TEXT);
    gfx_text(5, 14, "PRESS START", PAL_TEXT);
    gfx_text(0, 17, VERSION, PAL_TEXT);
    input_reset();
    while ((input_update() & (J_START | J_A)) == 0) {
        wait_vbl_done();
    }
    sound_select();
    rng_seed(rng_next() ^ sys_time ^ ((uint16_t)DIV_REG << 8));
}

void main(void)
{
    static const char *const modes[] = {"STAGE", "ENDLESS", "CHALLENGE", "PATTERN"};
    uint8_t mode = 0;

    cpu_fast();
    sound_init();
    music_init();
    gfx_init();
    save_load();

    title_screen();
    for (;;) {
        mode = menu_choose("LIGHTS PUZZLE", modes, 4, mode, 1);
        if (mode == MENU_BACK) {
            mode = 0;
            title_screen();
        } else if (mode == 0) {
            run_stages();
        } else {
            run_endless(mode - 1);
        }
    }
}
