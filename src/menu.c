#include <gb/gb.h>
#include "menu.h"
#include "gfx.h"
#include "input.h"
#include "music.h"
#include "sound.h"

#define MENU_TOP 6

uint8_t menu_choose(const char *title, const char *const *items, uint8_t count, uint8_t start, uint8_t allow_back)
{
    uint8_t sel = start;
    uint8_t i, keys;
    music_play(MUSIC_TITLE);
    gfx_clear();
    gfx_text(1, 1, title, PAL_ACCENT);
    gfx_text(0, 17, allow_back ? "A:SELECT  B:BACK" : "A:SELECT", PAL_TEXT);
    input_reset();
    for (;;) {
        for (i = 0; i != count; i++) {
            uint8_t pal = i == sel ? PAL_ACCENT : PAL_TEXT;
            gfx_text(3, MENU_TOP + i * 2, i == sel ? ">" : " ", pal);
            gfx_text(5, MENU_TOP + i * 2, items[i], pal);
        }
        do {
            wait_vbl_done();
            keys = input_update();
        } while (keys == 0);
        if (keys & (J_A | J_START)) {
            sound_select();
            return sel;
        }
        if ((keys & J_B) && allow_back) {
            return MENU_BACK;
        }
        if ((keys & J_UP) && sel != 0) {
            sel--;
            sound_move();
        }
        if ((keys & J_DOWN) && sel + 1 != count) {
            sel++;
            sound_move();
        }
    }
}

#define WORLD_ROW(w) (2 + (w) * 3)
#define STAGE_X(s) (3 + (s) * 3)

static void draw_stage(const Progress *p, uint8_t stage, uint8_t selected)
{
    char buf[3];
    uint8_t w = stage / STAGES_PER_WORLD;
    uint8_t s = stage % STAGES_PER_WORLD;
    if (!progress_world_open(p, w)) {
        buf[0] = '-';
        buf[1] = '-';
    } else {
        buf[0] = '1' + s;
        buf[1] = progress_star(p, stage) ? '*' : progress_cleared(p, stage) ? '+' : ' ';
    }
    buf[2] = 0;
    gfx_text(STAGE_X(s), WORLD_ROW(w) + 1, buf, selected ? PAL_ACCENT : PAL_TEXT);
}

uint8_t stage_select(const Progress *p, uint8_t start)
{
    static const char *const sizes[WORLD_COUNT] = {"3X3", "4X4", "5X5", "6X6"};
    uint8_t sel = start;
    uint8_t w, s, keys;

    music_play(MUSIC_TITLE);
    gfx_clear();
    gfx_text(1, 0, "STAGE SELECT", PAL_ACCENT);
    for (w = 0; w != WORLD_COUNT; w++) {
        gfx_text(1, WORLD_ROW(w), "WORLD", PAL_TEXT);
        gfx_number(7, WORLD_ROW(w), w + 1, 1, PAL_TEXT);
        gfx_text(10, WORLD_ROW(w), progress_world_open(p, w) ? sizes[w] : "LOCKED", PAL_TEXT);
        for (s = 0; s != STAGES_PER_WORLD; s++) {
            draw_stage(p, w * STAGES_PER_WORLD + s, 0);
        }
    }
    gfx_text(1, 14, "STARS", PAL_TEXT);
    gfx_number(7, 14, progress_star_count(p), 2, PAL_TEXT);
    gfx_text(9, 14, "/24", PAL_TEXT);
    gfx_text(1, 15, "*:PERFECT +:CLEAR", PAL_TEXT);
    gfx_text(0, 17, "A:PLAY  B:BACK", PAL_TEXT);
    input_reset();

    for (;;) {
        draw_stage(p, sel, 1);
        do {
            wait_vbl_done();
            keys = input_update();
        } while (keys == 0);
        if (keys & (J_A | J_START)) {
            sound_select();
            return sel;
        }
        if (keys & (J_B | J_SELECT)) {
            return MENU_BACK;
        }
        draw_stage(p, sel, 0);
        w = sel / STAGES_PER_WORLD;
        s = sel % STAGES_PER_WORLD;
        if ((keys & J_LEFT) && s != 0) {
            s--;
        }
        if ((keys & J_RIGHT) && s + 1 != STAGES_PER_WORLD) {
            s++;
        }
        if ((keys & J_UP) && w != 0) {
            w--;
        }
        if ((keys & J_DOWN) && w + 1 != WORLD_COUNT && progress_world_open(p, w + 1)) {
            w++;
        }
        if (w * STAGES_PER_WORLD + s != sel) {
            sound_move();
        }
        sel = w * STAGES_PER_WORLD + s;
    }
}
