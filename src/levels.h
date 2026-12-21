#ifndef LEVELS_H
#define LEVELS_H

#include <stdint.h>

/* エンドレスと最短チャレンジの、面の番号（1から）ごとの盤の大きさと最短手数の範囲。
   1〜5面は 3×3、6〜15面は 4×4、16〜30面は 5×5、31面からは 6×6。
   最短手数の範囲はステージの同じ大きさのワールドに合わせる。 */
typedef struct {
    uint8_t n;
    uint8_t lo;
    uint8_t hi;
} Level;

void level_for(uint16_t number, Level *out);

/* 記録の上位3つ（多い順）。 */
#define RECORD_COUNT 3
#define RECORD_NONE 0xFF

/* value を記録に入れ、入った順位（0〜2）を返す。入らなければ RECORD_NONE。0 は入れない。 */
uint8_t records_add(uint16_t *top, uint16_t value);

#endif
