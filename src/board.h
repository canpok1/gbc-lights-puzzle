#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>

/* 盤の大きさは 3×3〜6×6。 */
#define BOARD_MIN_N 3
#define BOARD_MAX_N 6
#define BOARD_MAX_CELLS (BOARD_MAX_N * BOARD_MAX_N)

/* マスの色。押すと 赤→緑→青→赤 の順に進む。 */
#define COLOR_RED 0
#define COLOR_GREEN 1
#define COLOR_BLUE 2
#define COLOR_COUNT 3

typedef struct {
    uint8_t n;                       /* 1辺のマスの数 */
    uint8_t cell[BOARD_MAX_CELLS];   /* 左上から行ごとに並べた色 */
} Board;

/* すべてのマスを color にする。 */
void board_fill(Board *b, uint8_t n, uint8_t color);

/* (x, y) のマスと上下左右のマスの色を times 回ぶん進める（times は 0〜2）。
   3回押すと元に戻るので、2回進めると1回押したのを取り消せる。 */
void board_press(Board *b, uint8_t x, uint8_t y, uint8_t times);

/* すべてのマスが同じ色なら 1。 */
uint8_t board_solved(const Board *b);

/* a と b の大きさと全マスの色が同じなら 1。 */
uint8_t board_equals(const Board *a, const Board *b);

#endif
