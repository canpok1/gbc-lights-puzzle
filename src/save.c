#include <gb/gb.h>
#include <string.h>
#include "save.h"

SaveData save;

/* 電池付き RAM の先頭（MBC5 の RAM バンク 0） */
#define SRAM ((uint8_t *)0xA000)

void save_load(void)
{
    ENABLE_RAM;
    SWITCH_RAM(0);
    memcpy(&save, SRAM, sizeof save);
    DISABLE_RAM;
    if (!save_valid(&save)) {
        save_reset(&save);
        save_write();
    }
}

void save_write(void)
{
    save_seal(&save);
    ENABLE_RAM;
    SWITCH_RAM(0);
    memcpy(SRAM, &save, sizeof save);
    DISABLE_RAM;
}
