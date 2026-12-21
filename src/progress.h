#ifndef PROGRESS_H
#define PROGRESS_H

#include <stdint.h>

/* ステージは 4ワールド × 6面 */
#define WORLD_COUNT 4
#define STAGES_PER_WORLD 6
#define STAGE_COUNT (WORLD_COUNT * STAGES_PER_WORLD)

/* ステージの進み具合。面の番号 i（0〜23）はビット i に入れる。 */
typedef struct {
    uint8_t cleared[3];  /* クリアした面 */
    uint8_t stars[3];    /* 最短手数でクリアした面（星） */
} Progress;

void progress_init(Progress *p);
uint8_t progress_cleared(const Progress *p, uint8_t stage);
uint8_t progress_star(const Progress *p, uint8_t stage);
/* stage をクリアしたことを記録する。perfect なら星も付ける（一度付いた星は消えない）。 */
void progress_clear(Progress *p, uint8_t stage, uint8_t perfect);
/* ワールド w を遊べるか。ワールド1はいつでも、それ以外は前のワールドを全部クリアしたら。 */
uint8_t progress_world_open(const Progress *p, uint8_t world);
/* 全24面をクリアしたか */
uint8_t progress_all_cleared(const Progress *p);
/* 星の数 */
uint8_t progress_star_count(const Progress *p);

#endif
