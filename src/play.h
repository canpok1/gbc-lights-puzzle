#ifndef PLAY_H
#define PLAY_H

#include <stdint.h>
#include "board.h"

/* 1面を遊ぶ画面の設定。 */
typedef struct {
    const char *title;    /* 1行目に出す面の名前 */
    Board start;          /* 最初の盤 */
    const Board *target;  /* 目標の模様（模様合わせ）。NULL なら全マス同じ色がゴール */
    uint8_t min_moves;    /* 最短手数 */
    uint8_t allow_undo;   /* B で戻せるか */
    uint8_t move_limit;   /* 押した回数がこれに達して揃わなければ失敗。0 なら制限なし。
                             B で戻しても RESET でやり直しても、押した回数は減らない */
} PlayConfig;

#define PLAY_CLEAR 0   /* 揃えた */
#define PLAY_FAIL 1    /* 手数の制限を超えた */
#define PLAY_QUIT 2    /* ポーズメニューの QUIT でやめた */

/* 面を遊び、結果を返す。moves に使った手数を書く。 */
uint8_t play_run(const PlayConfig *cfg, uint16_t *moves);

#endif
