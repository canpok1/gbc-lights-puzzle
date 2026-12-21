#include <gb/gb.h>
#include "play.h"
#include "gfx.h"
#include "input.h"
#include "music.h"
#include "sound.h"

#define MSG_ROW 16
#define HELP_ROW 17
#define MOVES_MAX 999

static Board board;
/* 押したマスの番号。256 個の輪にして、古いものから上書きする。 */
static uint8_t history[256];
static uint8_t history_top;    /* 次に書く位置 */
static uint8_t history_count;  /* 戻せる数（最大 255） */
static uint8_t cursor_x;
static uint8_t cursor_y;

static uint8_t pushes;  /* この面で A を押した回数（戻しても減らない） */

static void draw_moves(const PlayConfig *cfg, uint16_t moves)
{
    gfx_number(7, 1, moves, 3, PAL_TEXT);
    if (cfg->move_limit != 0) {
        gfx_number(7, 2, cfg->move_limit - pushes, 3, PAL_TEXT);
    }
}

static void restart(const PlayConfig *cfg, uint16_t *moves)
{
    board = cfg->start;
    history_top = 0;
    history_count = 0;
    *moves = 0;
    gfx_board_colors(&board);
    draw_moves(cfg, 0);
}

static void wait_a(void)
{
    input_reset();
    while ((input_update() & J_A) == 0) {
        wait_vbl_done();
    }
}

#define PAUSE_CONTINUE 0
#define PAUSE_RESET 1
#define PAUSE_QUIT 2
#define GOAL_CYCLE_FRAMES 60  /* 「どの色でも」の GOAL の色を変える間隔（約1秒） */
#define PAUSE_TOP 3  /* ポーズメニューで覆う最初の行（上の3行は面の名前と手数のまま見せる） */

/* START で開くポーズメニュー。操作方法と色の順番を出し、続ける・やり直す・やめるを選ばせる。
   B か START でも続ける。 */
static uint8_t pause_menu(const PlayConfig *cfg)
{
    static const char *const items[3] = {"CONTINUE", "RESET", "QUIT"};
    uint8_t sel = PAUSE_CONTINUE;
    uint8_t i, keys;

    gfx_cursor_hide();
    gfx_win_open(PAUSE_TOP);
    gfx_win_text(7, 0, "PAUSE", PAL_ACCENT);
    gfx_win_text(1, 6, "DOT : COLOR AFTER A", PAL_TEXT);
    gfx_win_text(1, 8, "CONTROLS", PAL_TEXT);
    gfx_win_text(2, 9, "+PAD  MOVE", PAL_TEXT);
    gfx_win_text(2, 10, "A     PUSH", PAL_TEXT);
    gfx_win_text(2, 11, cfg->allow_undo ? "B     UNDO" : "B     -", PAL_TEXT);
    gfx_win_text(2, 12, "START MENU", PAL_TEXT);
    gfx_win_text(1, 14, "COLORS", PAL_TEXT);
    gfx_win_color_order(8, 14);
    input_reset();
    for (;;) {
        for (i = 0; i != 3; i++) {
            uint8_t pal = i == sel ? PAL_ACCENT : PAL_TEXT;
            gfx_win_text(5, 2 + i, i == sel ? ">" : " ", pal);
            gfx_win_text(7, 2 + i, items[i], pal);
        }
        do {
            wait_vbl_done();
            keys = input_update();
        } while (keys == 0);
        if (keys & (J_B | J_START)) {
            sel = PAUSE_CONTINUE;
            break;
        }
        if (keys & J_A) {
            sound_select();
            break;
        }
        if ((keys & J_UP) && sel != 0) {
            sel--;
            sound_move();
        }
        if ((keys & J_DOWN) && sel != 2) {
            sel++;
            sound_move();
        }
    }
    gfx_win_close();
    gfx_cursor(cursor_x, cursor_y);
    input_reset();
    return sel;
}

uint8_t play_run(const PlayConfig *cfg, uint16_t *moves)
{
    uint8_t n = cfg->start.n;
    uint8_t keys;
    uint8_t goal_color = 0;  /* 目標が「どの色でも」のとき、GOAL に今見せている色 */
    uint8_t goal_timer = 0;

    music_play(MUSIC_PLAY);
    gfx_clear();
    gfx_text(1, 0, cfg->title, PAL_ACCENT);
    gfx_text(1, 1, "MOVES", PAL_TEXT);
    gfx_text(12, 1, "MIN", PAL_TEXT);
    gfx_number(16, 1, cfg->min_moves, 3, PAL_TEXT);
    if (cfg->move_limit != 0) {
        gfx_text(1, 2, "LEFT", PAL_TEXT);
    }
    gfx_text(5, HELP_ROW, "START:MENU", PAL_TEXT);

    board = cfg->start;
    pushes = 0;
    gfx_board_draw(&board, cfg->target);
    restart(cfg, moves);
    cursor_x = n >> 1;
    cursor_y = cursor_x;
    gfx_cursor(cursor_x, cursor_y);
    gfx_preview(cursor_x, cursor_y);
    input_reset();

    for (;;) {
        wait_vbl_done();
        keys = input_update();
        if (cfg->target == NULL && ++goal_timer == GOAL_CYCLE_FRAMES) {
            goal_timer = 0;
            goal_color = goal_color == 2 ? 0 : goal_color + 1;
            gfx_goal_any(goal_color);
        }

        if (keys & J_START) {
            uint8_t choice = pause_menu(cfg);
            if (choice == PAUSE_QUIT) {
                return PLAY_QUIT;
            }
            if (choice == PAUSE_RESET) {
                restart(cfg, moves);
            }
            continue;
        }
        {
            uint8_t old_x = cursor_x;
            uint8_t old_y = cursor_y;
            if ((keys & J_LEFT) && cursor_x != 0) {
                cursor_x--;
            }
            if ((keys & J_RIGHT) && cursor_x + 1 != n) {
                cursor_x++;
            }
            if ((keys & J_UP) && cursor_y != 0) {
                cursor_y--;
            }
            if ((keys & J_DOWN) && cursor_y + 1 != n) {
                cursor_y++;
            }
            if (cursor_x != old_x || cursor_y != old_y) {
                sound_move();
                gfx_cursor(cursor_x, cursor_y);
                gfx_preview(cursor_x, cursor_y);
            }
        }

        if (keys & J_A) {
            board_press(&board, cursor_x, cursor_y, 1);
            sound_push();
            history[history_top++] = cursor_y * n + cursor_x;
            if (history_count != 255) {
                history_count++;
            }
            if (*moves != MOVES_MAX) {
                (*moves)++;
            }
            if (pushes != 255) {
                pushes++;
            }
            gfx_board_colors(&board);
            draw_moves(cfg, *moves);
            if (cfg->target != NULL ? board_equals(&board, cfg->target) : board_solved(&board)) {
                gfx_cursor_hide();
                gfx_preview_hide();
                if (cfg->target == NULL) {
                    gfx_goal_any(board.cell[0]);  /* そろえた色で GOAL を止める */
                }
                sound_clear();
                if (*moves <= cfg->min_moves) {
                    gfx_text(2, MSG_ROW, "PERFECT!  A:NEXT", PAL_ACCENT);
                } else {
                    gfx_text(2, MSG_ROW, "CLEAR!    A:NEXT", PAL_TEXT);
                }
                wait_a();
                return PLAY_CLEAR;
            }
            if (cfg->move_limit != 0 && pushes >= cfg->move_limit) {
                gfx_cursor_hide();
                gfx_preview_hide();
                sound_over();
                gfx_text(2, MSG_ROW, "OVER!     A:NEXT", PAL_ACCENT);
                wait_a();
                return PLAY_FAIL;
            }
        } else if ((keys & J_B) && cfg->allow_undo && history_count != 0) {
            uint8_t i = history[--history_top];
            history_count--;
            board_press(&board, i % n, i / n, 2);
            sound_undo();
            (*moves)--;
            gfx_board_colors(&board);
            draw_moves(cfg, *moves);
        }
    }
}
