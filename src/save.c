#include <gb/gb.h>
#include <string.h>
#include "save.h"

SaveData save;

/* 電池付き RAM（MBC5 の RAM バンク 0）の、保存の2つの場所 */
#define SLOT0 ((uint8_t *)0xA000)
#define SLOT1 ((uint8_t *)0xA040)

static uint8_t current_slot;  /* 最後に読み書きした場所 */

void save_load(void)
{
    static uint8_t raw0[SAVE_SLOT_SIZE];
    static uint8_t raw1[SAVE_SLOT_SIZE];
    static SaveData slot1;
    uint8_t pick;
    ENABLE_RAM;
    SWITCH_RAM(0);
    memcpy(raw0, SLOT0, SAVE_SLOT_SIZE);
    memcpy(raw1, SLOT1, SAVE_SLOT_SIZE);
    DISABLE_RAM;
    /* 版1の中身は版2に直して読む */
    save_decode(raw0, &save);
    save_decode(raw1, &slot1);
    pick = save_pick(&save, &slot1);
    if (pick == 1) {
        save = slot1;
    }
    if (pick == SAVE_NONE) {
        save_reset(&save);
        current_slot = 1;  /* 次の save_write は場所 0 へ書く */
        save_write();
    } else {
        current_slot = pick;
    }
}

void save_write(void)
{
    current_slot ^= 1;
    save.generation++;
    save_seal(&save);
    ENABLE_RAM;
    SWITCH_RAM(0);
    memcpy(current_slot ? SLOT1 : SLOT0, &save, sizeof save);
    DISABLE_RAM;
}
