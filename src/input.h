#ifndef INPUT_H
#define INPUT_H

#include <stdint.h>

/* 毎フレーム1回呼ぶ。押した瞬間のボタン（J_A など）を返す。
   十字キーは押し続けると、少し待ってから一定の間隔でくり返す。 */
uint8_t input_update(void);

/* いま押されているボタン。 */
extern uint8_t input_held;

/* 前のフレームから押されていたボタンを、押した瞬間と見なさないようにする。
   画面を切り替えた直後に呼ぶ。 */
void input_reset(void);

#endif
