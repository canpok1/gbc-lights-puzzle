#ifndef SAVE_FORMAT_H
#define SAVE_FORMAT_H

#include <stdint.h>
#include "levels.h"
#include "progress.h"

/* 電池付き RAM（$A000〜）に置く中身。
   magic と version が違うか、sum が合わなければ、まっさらから始める。 */
#define SAVE_VERSION 1

typedef struct {
    char magic[4];                          /* "LGT3" */
    uint8_t version;
    Progress progress;
    uint16_t endless[RECORD_COUNT];
    uint16_t challenge[RECORD_COUNT];
    uint8_t sum;                            /* ここまでのバイトの和 */
} SaveData;

/* 中身をまっさらにする（magic・version・sum も入れる）。 */
void save_reset(SaveData *d);
/* sum を入れ直す。中身を変えたら書き出す前に呼ぶ。 */
void save_seal(SaveData *d);
/* magic・version・sum が正しければ 1。 */
uint8_t save_valid(const SaveData *d);

#endif
