#ifndef TILES_H
#define TILES_H

#include <stdint.h>

/* マスの4タイル（左上・右上・左下・右下）。2bpp。 */
extern const uint8_t cell_tiles[4 * 16];
/* 押すと色が変わるマスの4タイル。真ん中に次の色（色3）の丸がある。 */
extern const uint8_t preview_tiles[4 * 16];
/* 色の見本の小さな四角。 */
extern const uint8_t swatch_tile[16];
/* カーソルの角（左上）。2bpp。 */
extern const uint8_t cursor_tile[16];

#endif
