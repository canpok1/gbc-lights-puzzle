#include <gb/gb.h>
#include <gb/cgb.h>
#include "gfx.h"
#include "font.h"
#include "tiles.h"

#define TILE_SPACE 32
#define TILE_CELL 128
#define BOARD_TOP 3      /* 盤を置く行の範囲（3〜16行目） */
#define BOARD_ROWS 14

static const palette_color_t bkg_palettes[] = {
    /* 文字: 地・(未使用)・(未使用)・白 */
    RGB8(16, 20, 40), RGB8(16, 20, 40), RGB8(16, 20, 40), RGB8(240, 240, 240),
    /* 赤: 地・赤・明るい赤・暗い赤 */
    RGB8(16, 20, 40), RGB8(224, 40, 40), RGB8(255, 160, 150), RGB8(120, 16, 16),
    /* 緑 */
    RGB8(16, 20, 40), RGB8(40, 200, 64), RGB8(170, 255, 170), RGB8(16, 100, 32),
    /* 青 */
    RGB8(16, 20, 40), RGB8(48, 96, 255), RGB8(160, 200, 255), RGB8(16, 40, 128),
    /* 黄色い文字 */
    RGB8(16, 20, 40), RGB8(16, 20, 40), RGB8(16, 20, 40), RGB8(255, 220, 64),
};

static const palette_color_t sprite_palettes[] = {
    /* カーソル: 透明・白・黒・(未使用) */
    RGB8(0, 0, 0), RGB8(255, 255, 255), RGB8(0, 0, 0), RGB8(255, 220, 64),
};

static uint8_t board_x;  /* 盤の左上のタイルの位置 */
static uint8_t board_y;

void gfx_init(void)
{
    DISPLAY_OFF;
    set_bkg_palette(0, 5, bkg_palettes);
    set_sprite_palette(0, 1, sprite_palettes);
    set_1bpp_colors(3, 0);
    set_bkg_1bpp_data(FONT_FIRST, FONT_COUNT, font_data);
    set_bkg_data(TILE_CELL, 4, cell_tiles);
    set_sprite_data(0, 1, cursor_tile);
    set_sprite_tile(0, 0);
    set_sprite_tile(1, 0);
    set_sprite_tile(2, 0);
    set_sprite_tile(3, 0);
    set_sprite_prop(0, 0);
    set_sprite_prop(1, S_FLIPX);
    set_sprite_prop(2, S_FLIPY);
    set_sprite_prop(3, S_FLIPX | S_FLIPY);
    gfx_clear();
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;
}

void gfx_clear(void)
{
    VBK_REG = VBK_ATTRIBUTES;
    fill_bkg_rect(0, 0, SCREEN_W, SCREEN_H, PAL_TEXT);
    VBK_REG = VBK_TILES;
    fill_bkg_rect(0, 0, SCREEN_W, SCREEN_H, TILE_SPACE);
    gfx_cursor_hide();
}

void gfx_text(uint8_t x, uint8_t y, const char *s, uint8_t pal)
{
    uint8_t len = 0;
    while (s[len] != 0) {
        len++;
    }
    if (len == 0) {
        return;
    }
    VBK_REG = VBK_ATTRIBUTES;
    fill_bkg_rect(x, y, len, 1, pal);
    VBK_REG = VBK_TILES;
    set_bkg_tiles(x, y, len, 1, (const uint8_t *)s);
}

void gfx_number(uint8_t x, uint8_t y, uint16_t value, uint8_t width, uint8_t pal)
{
    char buf[6];
    uint8_t i = width;
    buf[width] = 0;
    do {
        buf[--i] = '0' + (char)(value % 10);
        value /= 10;
    } while (value != 0 && i != 0);
    while (i != 0) {
        buf[--i] = ' ';
    }
    gfx_text(x, y, buf, pal);
}

void gfx_board_draw(const Board *b)
{
    static const uint8_t top[2] = {TILE_CELL, TILE_CELL + 1};
    static const uint8_t bottom[2] = {TILE_CELL + 2, TILE_CELL + 3};
    uint8_t n = b->n;
    uint8_t x, y;
    board_x = (SCREEN_W - n * 2) / 2;
    board_y = BOARD_TOP + (BOARD_ROWS - n * 2) / 2;
    VBK_REG = VBK_TILES;
    for (y = 0; y < n; y++) {
        for (x = 0; x < n; x++) {
            set_bkg_tiles(board_x + x * 2, board_y + y * 2, 2, 1, top);
            set_bkg_tiles(board_x + x * 2, board_y + y * 2 + 1, 2, 1, bottom);
        }
    }
    gfx_board_colors(b);
}

void gfx_board_colors(const Board *b)
{
    uint8_t row[BOARD_MAX_N * 2];
    uint8_t n = b->n;
    uint8_t x, y;
    const uint8_t *cell = b->cell;
    VBK_REG = VBK_ATTRIBUTES;
    for (y = 0; y != n; y++) {
        for (x = 0; x != n; x++) {
            uint8_t pal = PAL_CELL + *cell++;
            row[x * 2] = pal;
            row[x * 2 + 1] = pal;
        }
        set_bkg_tiles(board_x, board_y + y * 2, n * 2, 1, row);
        set_bkg_tiles(board_x, board_y + y * 2 + 1, n * 2, 1, row);
    }
    VBK_REG = VBK_TILES;
}

void gfx_cell(uint8_t tx, uint8_t ty, uint8_t color)
{
    static const uint8_t top[2] = {TILE_CELL, TILE_CELL + 1};
    static const uint8_t bottom[2] = {TILE_CELL + 2, TILE_CELL + 3};
    VBK_REG = VBK_ATTRIBUTES;
    fill_bkg_rect(tx, ty, 2, 2, PAL_CELL + color);
    VBK_REG = VBK_TILES;
    set_bkg_tiles(tx, ty, 2, 1, top);
    set_bkg_tiles(tx, ty + 1, 2, 1, bottom);
}

void gfx_cursor(uint8_t x, uint8_t y)
{
    /* スプライトの座標は画面の左上が (8, 16)。 */
    uint8_t px = (board_x + x * 2) * 8 + 8;
    uint8_t py = (board_y + y * 2) * 8 + 16;
    move_sprite(0, px, py);
    move_sprite(1, px + 8, py);
    move_sprite(2, px, py + 8);
    move_sprite(3, px + 8, py + 8);
}

void gfx_cursor_hide(void)
{
    move_sprite(0, 0, 0);
    move_sprite(1, 0, 0);
    move_sprite(2, 0, 0);
    move_sprite(3, 0, 0);
}
