#ifndef SAVE_H
#define SAVE_H

#include "save_format.h"

/* ゲーム中の進み具合と記録。save_load で電池付き RAM から読み、save_write で書く。 */
extern SaveData save;

void save_load(void);
void save_write(void);

#endif
