#include <gb/gb.h>
#include "music.h"

/* 曲のデータ（自作）。8分音符ごとに1つ、64個（8小節）でくり返す。 */
/* 音の高さの値。MIDI のノート番号 48（C3）から。周波数は 131072 / (2048 - x) Hz */
#define NOTE_FIRST 48
#define NOTE_COUNT 48
static const uint16_t note_x[NOTE_COUNT] = {
    1046, 1102, 1155, 1205, 1253, 1297, 1339, 1379, 1417, 1452, 1486, 1517,
    1547, 1575, 1602, 1627, 1650, 1673, 1694, 1714, 1732, 1750, 1767, 1783,
    1798, 1812, 1825, 1837, 1849, 1860, 1871, 1881, 1890, 1899, 1907, 1915,
    1923, 1930, 1936, 1943, 1949, 1954, 1959, 1964, 1969, 1974, 1978, 1982,
};

/* プレイ中の曲のメロディ（8分音符ごと。0=休み、1=のばす、ほかは MIDI のノート番号） */
static const uint8_t play_melody[] = {
    76, 1, 79, 1, 81, 79, 76, 1, 72, 1, 76, 1, 74, 72, 69, 1,
    77, 1, 81, 1, 79, 77, 76, 74, 74, 1, 79, 1, 77, 76, 74, 1,
    76, 1, 79, 1, 84, 1, 83, 81, 79, 1, 76, 1, 72, 1, 74, 76,
    77, 1, 76, 1, 74, 1, 72, 74, 74, 1, 71, 1, 67, 1, 0, 0,
};

/* プレイ中の曲のベース（同じ書き方。波形メモリのチャンネルは1オクターブ下で鳴る） */
static const uint8_t play_bass[] = {
    48, 1, 55, 1, 48, 1, 55, 1, 45, 1, 52, 1, 45, 1, 52, 1,
    41, 1, 48, 1, 41, 1, 48, 1, 43, 1, 50, 1, 43, 1, 50, 1,
    48, 1, 55, 1, 48, 1, 55, 1, 45, 1, 52, 1, 45, 1, 52, 1,
    41, 1, 48, 1, 41, 1, 48, 1, 43, 1, 50, 1, 43, 1, 47, 1,
};

/* タイトルの曲のメロディ */
static const uint8_t title_melody[] = {
    72, 1, 1, 1, 76, 1, 79, 1, 71, 1, 1, 1, 74, 1, 79, 1,
    69, 1, 1, 1, 72, 1, 76, 1, 77, 1, 76, 1, 74, 1, 72, 1,
    76, 1, 1, 1, 79, 1, 84, 1, 81, 1, 79, 1, 77, 1, 81, 1,
    79, 1, 1, 1, 77, 1, 74, 1, 72, 1, 1, 1, 0, 0, 0, 0,
};

/* タイトルの曲のベース */
static const uint8_t title_bass[] = {
    48, 1, 1, 1, 43, 1, 1, 1, 43, 1, 1, 1, 50, 1, 1, 1,
    45, 1, 1, 1, 52, 1, 1, 1, 41, 1, 1, 1, 48, 1, 1, 1,
    48, 1, 1, 1, 43, 1, 1, 1, 41, 1, 1, 1, 45, 1, 1, 1,
    43, 1, 1, 1, 47, 1, 1, 1, 48, 1, 1, 1, 43, 1, 1, 1,
};

#define SONG_STEPS 64

typedef struct {
    const uint8_t *melody;
    const uint8_t *bass;
    uint8_t frames_per_step;  /* 8分音符1つのフレーム数（テンポ） */
} Song;

static const Song songs[] = {
    {title_melody, title_bass, 14},
    {play_melody, play_bass, 11},
};

/* 波形メモリ（32 サンプル、4bit）。やわらかい三角波 */
static const uint8_t wave[16] = {
    0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF,
    0xFE, 0xDC, 0xBA, 0x98, 0x76, 0x54, 0x32, 0x10,
};

static volatile uint8_t current = MUSIC_NONE;
static uint8_t step;
static uint8_t timer;

static uint16_t note(uint8_t midi)
{
    return note_x[midi - NOTE_FIRST];
}

static void melody_note(uint8_t m)
{
    if (m == 1) {
        return;  /* のばす */
    }
    if (m == 0) {
        NR22_REG = 0x00;  /* 休み: 音量 0 */
        NR24_REG = 0x80;
        return;
    }
    {
        uint16_t x = note(m);
        NR21_REG = 0x40;  /* デューティ 25%（効果音の 50% と聞き分けやすくする） */
        NR22_REG = 0x84;  /* 音量 8 から、だんだん小さく */
        NR23_REG = (uint8_t)x;
        NR24_REG = 0x80 | (uint8_t)(x >> 8);
    }
}

static void bass_note(uint8_t m)
{
    if (m == 1) {
        return;
    }
    if (m == 0) {
        NR32_REG = 0x00;  /* 休み: 音を出さない */
        return;
    }
    {
        /* 波形メモリのチャンネルは同じ値で1オクターブ下が鳴るので、1オクターブ上の値を使う */
        uint16_t x = note(m + 12);
        NR30_REG = 0x80;
        NR32_REG = 0x40;  /* 音量 50% */
        NR33_REG = (uint8_t)x;
        NR34_REG = 0x80 | (uint8_t)(x >> 8);
    }
}

static void silence(void)
{
    NR22_REG = 0x00;
    NR24_REG = 0x80;
    NR30_REG = 0x00;
}

/* 毎フレームの VBlank 割り込みで呼ばれる */
static void music_tick(void)
{
    const Song *s;
    if (current == MUSIC_NONE) {
        return;
    }
    if (timer != 0) {
        timer--;
        return;
    }
    s = &songs[current];
    timer = s->frames_per_step - 1;
    melody_note(s->melody[step]);
    bass_note(s->bass[step]);
    step = (step + 1) & (SONG_STEPS - 1);
}

void music_init(void)
{
    uint8_t i;
    NR30_REG = 0x00;  /* 波形メモリを書く前にチャンネル3を止める */
    for (i = 0; i != 16; i++) {
        AUD3WAVE[i] = wave[i];
    }
    CRITICAL {
        add_VBL(music_tick);
    }
}

void music_play(uint8_t song)
{
    if (song == current) {
        return;
    }
    current = MUSIC_NONE;
    silence();
    step = 0;
    timer = 0;
    current = song;
}

void music_stop(void)
{
    current = MUSIC_NONE;
    silence();
}
