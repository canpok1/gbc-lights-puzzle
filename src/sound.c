#include <gb/gb.h>
#include "sound.h"

/* 音の高さの値 x。周波数は 131072 / (2048 - x) Hz。 */
#define NOTE_G4 1714
#define NOTE_C5 1798
#define NOTE_E5 1849
#define NOTE_G5 1881
#define NOTE_A5 1899
#define NOTE_C6 1923
#define NOTE_C4 1547

void sound_init(void)
{
    NR52_REG = 0x80;  /* 音を有効にする */
    NR50_REG = 0x77;  /* 左右とも最大の音量 */
    NR51_REG = 0xFF;  /* 4つのチャンネルすべてを左右へ */
}

/* env は NR12（音量の初期値と減り方）。 */
static void tone(uint16_t x, uint8_t env)
{
    NR10_REG = 0x00;            /* 周波数の掃引なし */
    NR11_REG = 0x80;            /* デューティ 50% */
    NR12_REG = env;
    NR13_REG = (uint8_t)x;
    NR14_REG = 0x80 | (uint8_t)(x >> 8);  /* 鳴らし始める */
}

void sound_push(void)
{
    tone(NOTE_A5, 0xA1);
}

void sound_undo(void)
{
    tone(NOTE_E5, 0x71);
}

void sound_move(void)
{
    NR41_REG = 0x3C;  /* 短く切る */
    NR42_REG = 0x51;  /* 音量 5 から、すぐ小さく */
    NR43_REG = 0x30;  /* 高めのノイズ */
    NR44_REG = 0xC0;  /* 鳴らし始め、長さで止める */
}

void sound_select(void)
{
    tone(NOTE_C6, 0x91);
}

static void wait_frames(uint8_t n)
{
    while (n-- != 0) {
        wait_vbl_done();
    }
}

void sound_clear(void)
{
    tone(NOTE_C5, 0xC2);
    wait_frames(5);
    tone(NOTE_E5, 0xC2);
    wait_frames(5);
    tone(NOTE_G5, 0xC2);
    wait_frames(5);
    tone(NOTE_C6, 0xC3);
    wait_frames(5);
}

void sound_over(void)
{
    tone(NOTE_G4, 0xC2);
    wait_frames(8);
    tone(NOTE_C4, 0xC4);
    wait_frames(12);
}
