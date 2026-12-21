#ifndef SAVE_FORMAT_H
#define SAVE_FORMAT_H

#include <stdint.h>
#include "levels.h"
#include "progress.h"

/* 電池付き RAM に置く中身。書いている途中で電源が切れても消えないよう、
   同じものを置く場所を2つ持ち、交互に書く。読むときは正しいもののうち generation の新しいほうを使う。
   magic と version が違うか、sum が合わないものは使わない。両方だめならまっさらから始める。 */
#define SAVE_VERSION 2
/* 電池付き RAM の1つの場所の大きさ。SaveData はこれより小さい */
#define SAVE_SLOT_SIZE 0x40

typedef struct {
    char magic[4];                          /* "LGT3" */
    uint8_t version;
    uint8_t generation;                     /* 書くたびに1増える（255 の次は 0） */
    Progress progress;
    uint16_t endless[RECORD_COUNT];
    uint16_t challenge[RECORD_COUNT];
    uint16_t pattern[RECORD_COUNT];         /* 版2で追加 */
    uint8_t sum;                            /* ここまでのバイトの和 */
} SaveData;

/* 中身をまっさらにする（magic・version・sum も入れる）。 */
void save_reset(SaveData *d);
/* sum を入れ直す。中身を変えたら書き出す前に呼ぶ。 */
void save_seal(SaveData *d);
/* magic・version・sum が正しければ 1。 */
uint8_t save_valid(const SaveData *d);
/* 電池付き RAM の1つの場所（SAVE_SLOT_SIZE バイト）を読む。正しい版2ならそのまま、
   正しい版1なら版2に直して（模様合わせの記録は 0）out に書く。どちらでもなければ
   out は save_valid が 0 になる中身にする。 */
void save_decode(const uint8_t *raw, SaveData *out);
/* 2つの場所のどちらを使うかを返す（0 か 1）。どちらも正しくなければ SAVE_NONE。 */
#define SAVE_NONE 0xFF
uint8_t save_pick(const SaveData *slot0, const SaveData *slot1);

#endif
