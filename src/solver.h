#ifndef SOLVER_H
#define SOLVER_H

#include <stdint.h>
#include "board.h"

/* 解けない盤のときに solver_min_moves が返す値。 */
#define SOLVER_UNSOLVABLE 0xFF

/* 盤 b を全マス同じ色にするのに要る最短の手数を返す。ゴールの色は3通りのうち
   いちばん少なく済むもの。解けなければ SOLVER_UNSOLVABLE。
   presses が NULL でなければ、最短の解で各マスを押す回数（0〜2）を書く。

   マス i を押す回数を p_i とすると、マス j の色は c_j + (j とその上下左右を
   押した回数の和) を3で割った余りになる。全マスをゴールの色 g にする条件は、
   mod 3 の連立一次方程式 A p = g - c になる。これを掃き出して、決まらない変数
   （4×4 で2個、5×5 で3個）の 3^k 通りとゴールの色3通りを調べ、押す回数の
   合計が最小のものを選ぶ。 */
uint8_t solver_min_moves(const Board *b, uint8_t *presses);

/* 盤 b を target と同じ模様にするのに要る最短の手数を返す（同じ大きさの盤）。
   解けなければ SOLVER_UNSOLVABLE。presses は solver_min_moves と同じ。 */
uint8_t solver_min_moves_to(const Board *b, const Board *target, uint8_t *presses);

#endif
