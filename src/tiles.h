#ifndef TILES_H
#define TILES_H

#include <stdint.h>

/* マスの4タイル（左上・右上・左下・右下）。2bpp。 */
extern const uint8_t cell_tiles[4 * 16];
/* カーソルの角（左上）。2bpp。 */
extern const uint8_t cursor_tile[16];

#endif
