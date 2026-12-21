#ifndef FONT_H
#define FONT_H

#include <stdint.h>

/* フォントは ASCII 32〜90 の文字を、同じ番号のタイルに置く。 */
#define FONT_FIRST 32
#define FONT_COUNT 59

extern const uint8_t font_data[FONT_COUNT * 8];

#endif
