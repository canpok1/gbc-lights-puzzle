#include <stddef.h>
#include "solver.h"

/* 係数の列が n*n 個、右辺が2列（-c と 1）。右辺を2列に分けておくと、
   ゴールの色 g の右辺は 1列目 + g × 2列目 で求まる。 */
#define COLS (BOARD_MAX_CELLS + 2)

static uint8_t m[BOARD_MAX_CELLS][COLS];
/* 行は入れ替えるときにポインタだけを入れ替える（GB では添字の掛け算が遅いため）。 */
static uint8_t *rows[BOARD_MAX_CELLS];
static uint8_t pivot_col[BOARD_MAX_CELLS];
static uint8_t free_col[BOARD_MAX_CELLS];
/* 決まらない変数の数は 3×3〜6×6 では最大3個（5×5） */
#define MAX_FREE 3
static uint8_t free_val[MAX_FREE];

/* a, b は 0〜2。 */
#define ADD3(a, b) ((uint8_t)((a) + (b)) >= 3 ? (uint8_t)((a) + (b) - 3) : (uint8_t)((a) + (b)))
static const uint8_t mul3[9] = {0, 0, 0, 0, 1, 2, 0, 2, 1}; /* mul3[a*3+b] = a*b mod 3 */
#define MUL3(a, b) mul3[(uint8_t)((a) * 3 + (b))]
#define NEG3(a) ((a) ? (uint8_t)(3 - (a)) : 0)

static void build(const Board *b, const Board *target, uint8_t cells)
{
    uint8_t n = b->n;
    uint8_t x, y, col;
    uint8_t j = 0;
    for (y = 0; y != n; y++) {
        for (x = 0; x != n; x++) {
            uint8_t *row = m[j];
            rows[j] = row;
            for (col = 0; col != cells; col++) {
                row[col] = 0;
            }
            /* マス j の色を変えるのは、j とその上下左右を押したとき。 */
            row[j] = 1;
            if (x != 0) {
                row[j - 1] = 1;
            }
            if (x + 1 != n) {
                row[j + 1] = 1;
            }
            if (y != 0) {
                row[j - n] = 1;
            }
            if (y + 1 != n) {
                row[j + n] = 1;
            }
            /* 右辺の1列目: 模様のゴールなら t_j - c_j、色をそろえるゴールなら -c_j */
            row[cells] = target != NULL ? ADD3(target->cell[j], NEG3(b->cell[j])) : NEG3(b->cell[j]);
            row[cells + 1] = 1;
            j++;
        }
    }
}

/* rk から f × pr の c 列目以降を引く（f は 1 か 2）。 */
static void subtract_row(uint8_t *rk, const uint8_t *pr, uint8_t f, uint8_t cnt)
{
    if (f == 1) {
        do {
            uint8_t v = *rk;
            uint8_t w = *pr++;
            if (v < w) {
                v += 3;
            }
            *rk++ = v - w;
        } while (--cnt);
    } else {
        /* 2 × pr を引くのは pr を足すのと同じ */
        do {
            uint8_t v = *rk + *pr++;
            if (v >= 3) {
                v -= 3;
            }
            *rk++ = v;
        } while (--cnt);
    }
}

/* 掃き出して簡約した階段行列にし、主成分のある行の数を返す。 */
static uint8_t eliminate(uint8_t cells, uint8_t *nfree)
{
    uint8_t r = 0;
    uint8_t c, k, col;
    uint8_t last = cells + 2;
    *nfree = 0;
    for (c = 0; c != cells; c++) {
        uint8_t *pr;
        uint8_t p = r;
        while (p != cells && rows[p][c] == 0) {
            p++;
        }
        if (p == cells) {
            free_col[(*nfree)++] = c;
            continue;
        }
        pr = rows[p];
        rows[p] = rows[r];
        rows[r] = pr;
        /* r 行目以降は c より左の列がすべて 0 なので、c 列目からだけ扱えばよい。 */
        if (pr[c] == 2) {
            for (col = c; col != last; col++) {
                pr[col] = NEG3(pr[col]); /* 2倍は -1倍と同じ */
            }
        }
        for (k = 0; k != cells; k++) {
            uint8_t *rk = rows[k];
            uint8_t f = rk[c];
            if (k == r || f == 0) {
                continue;
            }
            subtract_row(rk + c, pr + c, f, last - c);
        }
        pivot_col[r] = c;
        r++;
    }
    return r;
}

/* 決まらない変数の列を、変数ごとに続けて並べたもの。coef[f][k] = k 行目の free_col[f] 列。 */
static uint8_t coef[MAX_FREE][BOARD_MAX_CELLS];
/* いまの組み合わせでの各行の値（主成分の変数を押す回数） */
static uint8_t value[BOARD_MAX_CELLS];

/* ゴールの色 g で、決まらない変数がすべて 0 のときの value を作る。 */
static void set_goal(uint8_t rank, uint8_t cells, uint8_t g)
{
    uint8_t k;
    for (k = 0; k != rank; k++) {
        const uint8_t *rk = rows[k];
        uint8_t d = MUL3(g, rk[cells + 1]);
        value[k] = ADD3(rk[cells], d);
    }
}

/* 決まらない変数 f を1つ進める（2 の次は 0）。主成分の変数は f の係数ぶん減る。 */
static void step_free(uint8_t rank, uint8_t f)
{
    const uint8_t *cf = coef[f];
    uint8_t *v = value;
    uint8_t k = rank;
    free_val[f] = free_val[f] == 2 ? 0 : free_val[f] + 1;
    while (k-- != 0) {
        uint8_t x = *v;
        uint8_t w = *cf++;
        if (x < w) {
            x += 3;
        }
        *v++ = x - w;
    }
}

/* free_val を3進数の次の組み合わせに進める。一周したら 0 を返す。 */
static uint8_t next_combo(uint8_t rank, uint8_t nfree)
{
    uint8_t f;
    for (f = 0; f != nfree; f++) {
        step_free(rank, f);
        if (free_val[f] != 0) {
            return 1;
        }
    }
    return 0;
}

static uint8_t cost_now(uint8_t rank, uint8_t nfree)
{
    uint8_t cost = 0;
    uint8_t k;
    for (k = 0; k != nfree; k++) {
        cost += free_val[k];
    }
    for (k = 0; k != rank; k++) {
        cost += value[k];
    }
    return cost;
}

static uint8_t solve(const Board *b, const Board *target, uint8_t *presses)
{
    uint8_t cells = b->n * b->n;
    uint8_t nfree, rank, k, g, f;
    /* ビット g が立っていればゴールの色 g にできる。模様のゴールは g = 0 の1通りだけ */
    uint8_t goal_ok = target != NULL ? 0x01 : 0x07;
    uint8_t best = SOLVER_UNSOLVABLE;
    uint8_t best_g = 0;
    uint8_t best_free[MAX_FREE];

    build(b, target, cells);
    rank = eliminate(cells, &nfree);

    /* 係数が全部 0 になった行は、右辺も 0 でないと解けない。 */
    for (k = rank; k != cells; k++) {
        const uint8_t *rk = rows[k];
        for (g = 0; g != COLOR_COUNT; g++) {
            uint8_t d = MUL3(g, rk[cells + 1]);
            if (ADD3(rk[cells], d) != 0) {
                goal_ok &= (uint8_t)~(1 << g);
            }
        }
    }

    for (f = 0; f != nfree; f++) {
        for (k = 0; k != rank; k++) {
            coef[f][k] = rows[k][free_col[f]];
        }
    }
    for (g = 0; g != COLOR_COUNT; g++) {
        if ((goal_ok & (1 << g)) == 0) {
            continue;
        }
        set_goal(rank, cells, g);
        for (f = 0; f != nfree; f++) {
            free_val[f] = 0;
        }
        do {
            uint8_t cost = cost_now(rank, nfree);
            if (cost < best) {
                best = cost;
                best_g = g;
                for (f = 0; f != nfree; f++) {
                    best_free[f] = free_val[f];
                }
            }
        } while (next_combo(rank, nfree));
    }
    if (best != SOLVER_UNSOLVABLE && presses != NULL) {
        set_goal(rank, cells, best_g);
        for (f = 0; f != nfree; f++) {
            free_val[f] = 0;
            while (free_val[f] != best_free[f]) {
                step_free(rank, f);
            }
            presses[free_col[f]] = free_val[f];
        }
        for (k = 0; k != rank; k++) {
            presses[pivot_col[k]] = value[k];
        }
    }
    return best;
}

uint8_t solver_min_moves(const Board *b, uint8_t *presses)
{
    return solve(b, NULL, presses);
}

uint8_t solver_min_moves_to(const Board *b, const Board *target, uint8_t *presses)
{
    return solve(b, target, presses);
}
