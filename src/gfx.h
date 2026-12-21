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
/* 盤を画面の真ん中に描く。 */
void gfx_board_draw(const Board *b);
/* 盤の色だけを描き直す。 */
void gfx_board_colors(const Board *b);
/* 盤とは別に、タイルの位置 (tx, ty) に色 color のマスを1つ描く（タイトル用）。 */
void gfx_cell(uint8_t tx, uint8_t ty, uint8_t color);
void gfx_cursor(uint8_t x, uint8_t y);
void gfx_cursor_hide(void);

#endif
