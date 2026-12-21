#ifndef MENU_H
#define MENU_H

#include <stdint.h>
#include "progress.h"

#define MENU_BACK 0xFF

/* 項目を縦に並べて選ばせる。選んだ番号を返す。B で戻れるなら allow_back を 1 にし、戻ったら MENU_BACK。 */
uint8_t menu_choose(const char *title, const char *const *items, uint8_t count, uint8_t start, uint8_t allow_back);

/* ステージを選ばせる。選んだ面（0〜23）か、B・SELECT で戻ったら MENU_BACK を返す。 */
uint8_t stage_select(const Progress *p, uint8_t start);

#endif
