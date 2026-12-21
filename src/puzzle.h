#ifndef PUZZLE_H
#define PUZZLE_H

#include <stdint.h>
#include "board.h"

/* 1辺 n の盤を、最短 lo〜hi 手で揃う面になるようランダムに作り、最短手数を返す。
   ゴールの盤から「1回押すのを戻す（2回押す）」をくり返して崩すので、必ず解ける。
   何度か試しても範囲に入らなければ、1手以上の最後の面を使う。 */
uint8_t puzzle_generate(Board *b, uint8_t n, uint8_t lo, uint8_t hi);

/* 模様合わせの面を作る。target にランダムな模様を作り、そこから崩した盤を start に書いて、
   start を target にする最短手数を返す（範囲や作り直しは puzzle_generate と同じ）。
   target が全マス同じ色になったら作り直す（模様にならないため）。 */
uint8_t puzzle_generate_pattern(Board *start, Board *target, uint8_t n, uint8_t lo, uint8_t hi);

#endif
