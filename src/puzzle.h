#ifndef PUZZLE_H
#define PUZZLE_H

#include <stdint.h>
#include "board.h"

/* 1辺 n の盤を、最短 lo〜hi 手で揃う面になるようランダムに作り、最短手数を返す。
   ゴールの盤から「1回押すのを戻す（2回押す）」をくり返して崩すので、必ず解ける。
   何度か試しても範囲に入らなければ、1手以上の最後の面を使う。 */
uint8_t puzzle_generate(Board *b, uint8_t n, uint8_t lo, uint8_t hi);

#endif
