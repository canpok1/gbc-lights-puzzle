#ifndef GFX_H
#define GFX_H

#include <stdint.h>
#include "board.h"

/* 画面は 20×18 タイル。文字のタイルは ASCII と同じ番号。 */
#define SCREEN_W 20
#define SCREEN_H 18

/* 背景のパレット */
#define PAL_TEXT 0     /* 白い文字 */
#define PAL_CELL 1     /* 1〜3: 赤・緑・青のマス（PAL_CELL + 色） */
#define PAL_ACCENT 4   /* 黄色い文字 */

void gfx_init(void);
/* 画面を空白にし、カーソルを隠す。 */
void gfx_clear(void);
void gfx_text(uint8_t x, uint8_t y, const char *s, uint8_t pal);
/* 右寄せで width 桁の数を書く。 */
void gfx_number(uint8_t x, uint8_t y, uint16_t value, uint8_t width, uint8_t pal);
/* 盤を左に寄せて描き、右に GOAL として目標を小さく（1マス1タイルで）描く。
   target が NULL（どの色でもよいので全マス同じ色に）なら、1色の小さな盤と ANY を描く。
   色は gfx_goal_any で変える。 */
void gfx_board_draw(const Board *b, const Board *target);
/* target が NULL のときの GOAL の小さな盤を、全部 color で塗り直す。 */
void gfx_goal_any(uint8_t color);
/* (x, y) を押すと色が変わるマス（そこと上下左右）の真ん中に、次の色の丸を出す。
   前に出していた丸は消す。 */
void gfx_preview(uint8_t x, uint8_t y);
void gfx_preview_hide(void);
/* 色の順番（赤>緑>青>赤）を、タイル (tx, ty) から横に7タイルで描く。 */
void gfx_color_order(uint8_t tx, uint8_t ty);
/* 盤の色だけを描き直す。 */
void gfx_board_colors(const Board *b);
/* 盤とは別に、タイルの位置 (tx, ty) に色 color のマスを1つ描く（タイトル用）。 */
void gfx_cell(uint8_t tx, uint8_t ty, uint8_t color);
void gfx_cursor(uint8_t x, uint8_t y);

/* ウィンドウ（背景の上に重ねる層）。ポーズメニューに使う。
   gfx_win_open で画面の top 行目から下を覆って空白にし、gfx_win_close で隠す。座標はウィンドウの中のタイル位置。 */
void gfx_win_open(uint8_t top);
void gfx_win_close(void);
void gfx_win_text(uint8_t x, uint8_t y, const char *s, uint8_t pal);
void gfx_win_color_order(uint8_t tx, uint8_t ty);
void gfx_cursor_hide(void);

#endif
