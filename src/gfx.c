#include <gb/gb.h>
#include <gb/cgb.h>
#include "gfx.h"
#include "font.h"
#include "tiles.h"

#define TILE_SPACE 32
#define TILE_CELL 128     /* 4タイル: ふつうのマス */
#define TILE_PREVIEW 132  /* 4タイル: 押すと変わるマス */
#define TILE_SWATCH 136   /* 色の見本 */
#define BOARD_TOP 3      /* 盤を置く行の範囲（3〜16行目） */
#define BOARD_ROWS 14

/* マスの色。パレットの色3には「次の色」を入れ、押すと変わるマスの丸に使う。 */
#define C_BG RGB8(16, 20, 40)
#define C_RED RGB8(224, 40, 40)
#define C_GREEN RGB8(40, 200, 64)
#define C_BLUE RGB8(48, 96, 255)

static const palette_color_t bkg_palettes[] = {
    /* 文字: 地・(未使用)・(未使用)・白 */
    C_BG, C_BG, C_BG, RGB8(240, 240, 240),
    /* 赤: 地・赤・明るい赤・次の色（緑） */
    C_BG, C_RED, RGB8(255, 160, 150), C_GREEN,
    /* 緑: 地・緑・明るい緑・次の色（青） */
    C_BG, C_GREEN, RGB8(170, 255, 170), C_BLUE,
    /* 青: 地・青・明るい青・次の色（赤） */
    C_BG, C_BLUE, RGB8(160, 200, 255), C_RED,
    /* 黄色い文字 */
    C_BG, C_BG, C_BG, RGB8(255, 220, 64),
};

static const palette_color_t sprite_palettes[] = {
    /* カーソル: 透明・白・黒・(未使用) */
    RGB8(0, 0, 0), RGB8(255, 255, 255), RGB8(0, 0, 0), RGB8(255, 220, 64),
};

static uint8_t board_x;  /* 盤の左上のタイルの位置 */
static uint8_t board_y;
static uint8_t board_n;
static uint8_t preview_x = 0xFF;  /* 予告を出しているマス（0xFF なら出していない） */
static uint8_t preview_y;

void gfx_init(void)
{
    DISPLAY_OFF;
    set_bkg_palette(0, 5, bkg_palettes);
    set_sprite_palette(0, 1, sprite_palettes);
    set_1bpp_colors(3, 0);
    set_bkg_1bpp_data(FONT_FIRST, FONT_COUNT, font_data);
    set_bkg_data(TILE_CELL, 4, cell_tiles);
    set_bkg_data(TILE_PREVIEW, 4, preview_tiles);
    set_bkg_data(TILE_SWATCH, 1, swatch_tile);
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

/* マス (x, y) のタイルを描く。preview なら真ん中に次の色の丸を出す。 */
static void cell_tiles_at(uint8_t x, uint8_t y, uint8_t preview)
{
    uint8_t t = preview ? TILE_PREVIEW : TILE_CELL;
    uint8_t top[2];
    uint8_t bottom[2];
    top[0] = t;
    top[1] = t + 1;
    bottom[0] = t + 2;
    bottom[1] = t + 3;
    set_bkg_tiles(board_x + x * 2, board_y + y * 2, 2, 1, top);
    set_bkg_tiles(board_x + x * 2, board_y + y * 2 + 1, 2, 1, bottom);
}

/* (x, y) とその上下左右のマスを描き直す。 */
static void cross_tiles(uint8_t x, uint8_t y, uint8_t preview)
{
    cell_tiles_at(x, y, preview);
    if (x != 0) {
        cell_tiles_at(x - 1, y, preview);
    }
    if (x + 1 != board_n) {
        cell_tiles_at(x + 1, y, preview);
    }
    if (y != 0) {
        cell_tiles_at(x, y - 1, preview);
    }
    if (y + 1 != board_n) {
        cell_tiles_at(x, y + 1, preview);
    }
}

/* 右の目標の小さな盤の左上（タイル位置）。 */
static uint8_t goal_x(void)
{
    return SCREEN_W - 1 - board_n;              /* 右端から1タイル空ける */
}

static uint8_t goal_y(void)
{
    return board_y + (board_n * 2 - board_n) / 2;  /* 盤と縦の真ん中をそろえる */
}

/* 目標の小さな盤の色を塗る。t が NULL なら全部 any_color にする。 */
static void goal_colors(const Board *t, uint8_t any_color)
{
    uint8_t n = board_n;
    uint8_t tx = goal_x();
    uint8_t ty = goal_y();
    uint8_t x, y;
    uint8_t pals[BOARD_MAX_N];
    VBK_REG = VBK_ATTRIBUTES;
    for (y = 0; y != n; y++) {
        for (x = 0; x != n; x++) {
            pals[x] = PAL_CELL + (t != NULL ? t->cell[y * n + x] : any_color);
        }
        set_bkg_tiles(tx, ty + y, n, 1, pals);
    }
    VBK_REG = VBK_TILES;
}

static void draw_goal(const Board *t)
{
    uint8_t n = board_n;
    uint8_t tx = goal_x();
    uint8_t ty = goal_y();
    uint8_t x, y;
    uint8_t tiles[BOARD_MAX_N];
    gfx_text(tx + n / 2 - 2, ty - 1, "GOAL", PAL_ACCENT);
    if (t == NULL) {
        gfx_text(tx + (n - 1) / 2 - 1, ty + n, "ANY", PAL_TEXT);
    }
    for (x = 0; x != n; x++) {
        tiles[x] = TILE_SWATCH;
    }
    goal_colors(t, 0);
    VBK_REG = VBK_TILES;
    for (y = 0; y != n; y++) {
        set_bkg_tiles(tx, ty + y, n, 1, tiles);
    }
}

void gfx_goal_any(uint8_t color)
{
    goal_colors(NULL, color);
}

void gfx_board_draw(const Board *b, const Board *target)
{
    uint8_t n = b->n;
    uint8_t x, y;
    board_n = n;
    /* 盤を左に寄せ、右に目標の小さな盤を置く（盤と目標のあいだを空ける） */
    board_x = (SCREEN_W - 1 - n - n * 2) / 2;
    board_y = BOARD_TOP + (BOARD_ROWS - n * 2) / 2;
    preview_x = 0xFF;
    VBK_REG = VBK_TILES;
    for (y = 0; y < n; y++) {
        for (x = 0; x < n; x++) {
            cell_tiles_at(x, y, 0);
        }
    }
    gfx_board_colors(b);
    draw_goal(target);
}

void gfx_preview(uint8_t x, uint8_t y)
{
    if (x == preview_x && y == preview_y) {
        return;
    }
    VBK_REG = VBK_TILES;
    gfx_preview_hide();
    cross_tiles(x, y, 1);
    preview_x = x;
    preview_y = y;
}

void gfx_preview_hide(void)
{
    if (preview_x != 0xFF) {
        VBK_REG = VBK_TILES;
        cross_tiles(preview_x, preview_y, 0);
        preview_x = 0xFF;
    }
}

static const uint8_t order_pals[7] = {PAL_CELL, PAL_TEXT, PAL_CELL + 1, PAL_TEXT, PAL_CELL + 2, PAL_TEXT, PAL_CELL};
static const uint8_t order_tiles[7] = {TILE_SWATCH, '>', TILE_SWATCH, '>', TILE_SWATCH, '>', TILE_SWATCH};

void gfx_color_order(uint8_t tx, uint8_t ty)
{
    VBK_REG = VBK_ATTRIBUTES;
    set_bkg_tiles(tx, ty, 7, 1, order_pals);
    VBK_REG = VBK_TILES;
    set_bkg_tiles(tx, ty, 7, 1, order_tiles);
}

void gfx_win_open(uint8_t top)
{
    VBK_REG = VBK_ATTRIBUTES;
    fill_win_rect(0, 0, SCREEN_W, SCREEN_H, PAL_TEXT);
    VBK_REG = VBK_TILES;
    fill_win_rect(0, 0, SCREEN_W, SCREEN_H, TILE_SPACE);
    /* ウィンドウの左上は (WX - 7, WY) に出る */
    move_win(7, top * 8);
    SHOW_WIN;
}

void gfx_win_close(void)
{
    HIDE_WIN;
}

void gfx_win_text(uint8_t x, uint8_t y, const char *s, uint8_t pal)
{
    uint8_t len = 0;
    while (s[len] != 0) {
        len++;
    }
    VBK_REG = VBK_ATTRIBUTES;
    fill_win_rect(x, y, len, 1, pal);
    VBK_REG = VBK_TILES;
    set_win_tiles(x, y, len, 1, (const uint8_t *)s);
}

void gfx_win_color_order(uint8_t tx, uint8_t ty)
{
    VBK_REG = VBK_ATTRIBUTES;
    set_win_tiles(tx, ty, 7, 1, order_pals);
    VBK_REG = VBK_TILES;
    set_win_tiles(tx, ty, 7, 1, order_tiles);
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
