/* 盤と最短手数の計算をパソコンの C コンパイラで確かめるテスト。
   make test で動かす。 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/board.h"
#include "../src/solver.h"
#include "../src/puzzle.h"
#include "../src/rng.h"
#include "../src/progress.h"
#include "../src/stages.h"
#include "../src/levels.h"
#include "../src/save_format.h"

static int failures = 0;

#define CHECK(cond, ...)                                     \
    do {                                                     \
        if (!(cond)) {                                       \
            failures++;                                      \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);      \
            printf(__VA_ARGS__);                             \
            printf("\n");                                    \
        }                                                    \
    } while (0)

static void test_press(void)
{
    Board b;
    board_fill(&b, 3, COLOR_RED);
    board_press(&b, 0, 0, 1);
    /* 左上を押すと、左上・右・下の3マスが緑になる */
    CHECK(b.cell[0] == COLOR_GREEN && b.cell[1] == COLOR_GREEN && b.cell[3] == COLOR_GREEN, "corner press");
    CHECK(b.cell[2] == COLOR_RED && b.cell[4] == COLOR_RED, "corner press leaves others");
    board_press(&b, 1, 1, 1);
    CHECK(b.cell[4] == COLOR_GREEN && b.cell[1] == COLOR_BLUE && b.cell[3] == COLOR_BLUE, "center press");
    board_press(&b, 1, 1, 2);
    board_press(&b, 0, 0, 2);
    CHECK(board_solved(&b) && b.cell[0] == COLOR_RED, "undo by pressing twice more");
    board_fill(&b, 6, COLOR_BLUE);
    board_press(&b, 5, 5, 1);
    CHECK(b.cell[35] == COLOR_RED && b.cell[34] == COLOR_RED && b.cell[29] == COLOR_RED, "bottom-right press");
    CHECK(!board_solved(&b), "not solved after press");
}

/* 解が本当に盤を揃えるか */
static void check_presses_solve(const Board *b, const uint8_t *p, uint8_t moves, const char *label)
{
    Board t = *b;
    uint8_t x, y, sum = 0;
    for (y = 0; y < b->n; y++) {
        for (x = 0; x < b->n; x++) {
            uint8_t v = p[y * b->n + x];
            CHECK(v <= 2, "%s: press count %d", label, v);
            sum += v;
            board_press(&t, x, y, v);
        }
    }
    CHECK(board_solved(&t), "%s: presses do not solve", label);
    CHECK(sum == moves, "%s: presses sum %d != moves %d", label, sum, moves);
}

/* 3×3 は全 3^9 通りの盤を、揃った盤からの幅優先探索の手数と比べる。
   幅優先探索は揃った盤から逆向きにたどる（1回押すのを戻す＝2回押す）。 */
static void test_3x3_exhaustive(void)
{
    enum { STATES = 19683 };
    static uint8_t dist[STATES];
    static int queue[STATES];
    static const int pow3[9] = {1, 3, 9, 27, 81, 243, 729, 2187, 6561};
    int head = 0, tail = 0, s, i;
    memset(dist, 0xFF, sizeof dist);
    for (i = 0; i < 3; i++) {
        s = i * (STATES - 1) / 2; /* 全マス i の盤 */
        dist[s] = 0;
        queue[tail++] = s;
    }
    while (head < tail) {
        int cur = queue[head++];
        int cell;
        for (cell = 0; cell < 9; cell++) {
            Board b;
            int x = cell % 3, y = cell / 3, k, next = 0;
            b.n = 3;
            for (k = 0; k < 9; k++) {
                b.cell[k] = (cur / pow3[k]) % 3;
            }
            board_press(&b, x, y, 2);
            for (k = 0; k < 9; k++) {
                next += b.cell[k] * pow3[k];
            }
            if (dist[next] == 0xFF) {
                dist[next] = dist[cur] + 1;
                queue[tail++] = next;
            }
        }
    }
    for (s = 0; s < STATES; s++) {
        Board b;
        uint8_t p[BOARD_MAX_CELLS];
        uint8_t moves;
        int k;
        b.n = 3;
        for (k = 0; k < 9; k++) {
            b.cell[k] = (s / pow3[k]) % 3;
        }
        moves = solver_min_moves(&b, p);
        CHECK(moves == dist[s], "3x3 state %d: solver %d, bfs %d", s, moves, dist[s]);
        if (moves != SOLVER_UNSOLVABLE) {
            check_presses_solve(&b, p, moves, "3x3");
        }
    }
}

/* depth 手ちょうどで揃えられるか（押すマスの組み合わせを全部試す） */
static int solvable_in(Board *b, int start, int depth)
{
    int cell, cells = b->n * b->n;
    if (depth == 0) {
        return board_solved(b);
    }
    for (cell = start; cell < cells; cell++) {
        int x = cell % b->n, y = cell / b->n, times;
        for (times = 1; times <= 2 && times <= depth; times++) {
            int ok;
            board_press(b, x, y, times);
            ok = solvable_in(b, cell + 1, depth - times);
            board_press(b, x, y, 3 - times);
            if (ok) {
                return 1;
            }
        }
    }
    return 0;
}

/* 4×4〜6×6 はランダムに崩した盤で、解が揃うこと、崩した手数以下であること、
   それより少ない手数では揃わないことを確かめる */
static void test_random(uint8_t n, int scramble_max, int trials)
{
    int trial;
    char label[16];
    snprintf(label, sizeof label, "%dx%d", n, n);
    for (trial = 0; trial < trials; trial++) {
        Board b;
        uint8_t p[BOARD_MAX_CELLS];
        uint8_t moves;
        int k, scramble = 1 + rand() % scramble_max, d;
        board_fill(&b, n, rand() % 3);
        /* 1回押すのを戻す（2回押す）ことで崩すと、scramble 手以内で揃えられる */
        for (k = 0; k < scramble; k++) {
            board_press(&b, rand() % n, rand() % n, 2);
        }
        moves = solver_min_moves(&b, p);
        CHECK(moves <= scramble, "%s: moves %d > scramble %d", label, moves, scramble);
        if (moves == SOLVER_UNSOLVABLE) {
            continue;
        }
        check_presses_solve(&b, p, moves, label);
        for (d = 0; d < moves; d++) {
            CHECK(!solvable_in(&b, 0, d), "%s: solvable in %d < %d", label, d, moves);
        }
    }
}

/* 4×4 と 5×5 には解けない盤がある（決まらない変数がある＝A が正則でない） */
static void test_unsolvable(void)
{
    Board b;
    int found = 0, trial;
    for (trial = 0; trial < 200 && !found; trial++) {
        int k;
        b.n = 4;
        for (k = 0; k < 16; k++) {
            b.cell[k] = rand() % 3;
        }
        if (solver_min_moves(&b, NULL) == SOLVER_UNSOLVABLE) {
            found = 1;
        }
    }
    CHECK(found, "4x4: expected some unsolvable boards");
}

/* 模様のゴール: 3×3 は目標の模様から逆向きにたどる幅優先探索と、全 3^9 通りの盤で比べる */
static void test_pattern_3x3_exhaustive(void)
{
    enum { STATES = 19683 };
    static uint8_t dist[STATES];
    static int queue[STATES];
    static const int pow3[9] = {1, 3, 9, 27, 81, 243, 729, 2187, 6561};
    int trial;
    for (trial = 0; trial < 3; trial++) {
        Board target;
        int head = 0, tail = 0, s, k, t = 0;
        target.n = 3;
        for (k = 0; k < 9; k++) {
            target.cell[k] = rand() % 3;
            t += target.cell[k] * pow3[k];
        }
        memset(dist, 0xFF, sizeof dist);
        dist[t] = 0;
        queue[tail++] = t;
        while (head < tail) {
            int cur = queue[head++], cell;
            for (cell = 0; cell < 9; cell++) {
                Board b;
                int next = 0;
                b.n = 3;
                for (k = 0; k < 9; k++) {
                    b.cell[k] = (cur / pow3[k]) % 3;
                }
                board_press(&b, cell % 3, cell / 3, 2);
                for (k = 0; k < 9; k++) {
                    next += b.cell[k] * pow3[k];
                }
                if (dist[next] == 0xFF) {
                    dist[next] = dist[cur] + 1;
                    queue[tail++] = next;
                }
            }
        }
        for (s = 0; s < STATES; s++) {
            Board b;
            uint8_t p[BOARD_MAX_CELLS];
            uint8_t moves, x, y;
            b.n = 3;
            for (k = 0; k < 9; k++) {
                b.cell[k] = (s / pow3[k]) % 3;
            }
            moves = solver_min_moves_to(&b, &target, p);
            CHECK(moves == dist[s], "pattern 3x3 state %d: solver %d, bfs %d", s, moves, dist[s]);
            for (y = 0; y < 3; y++) {
                for (x = 0; x < 3; x++) {
                    board_press(&b, x, y, p[y * 3 + x]);
                }
            }
            CHECK(board_equals(&b, &target), "pattern 3x3 state %d: presses do not reach target", s);
        }
    }
}

/* 模様合わせの面: 4×4〜6×6 で、範囲に入り、解くと目標の模様になること */
static void test_generate_pattern(void)
{
    static const uint8_t lo[] = {2, 3, 5, 7};
    static const uint8_t hi[] = {4, 6, 8, 10};
    uint8_t n;
    int trial;
    rng_seed(7);
    for (n = 3; n <= 6; n++) {
        for (trial = 0; trial < 100; trial++) {
            Board start, target;
            uint8_t p[BOARD_MAX_CELLS], x, y;
            uint8_t moves = puzzle_generate_pattern(&start, &target, n, lo[n - 3], hi[n - 3]);
            CHECK(moves >= lo[n - 3] && moves <= hi[n - 3], "pattern %dx%d: generated %d", n, n, moves);
            CHECK(!board_solved(&target), "pattern %dx%d: target is one color", n, n);
            CHECK(!board_equals(&start, &target), "pattern %dx%d: already matched", n, n);
            CHECK(solver_min_moves_to(&start, &target, p) == moves, "pattern %dx%d: min mismatch", n, n);
            for (y = 0; y < n; y++) {
                for (x = 0; x < n; x++) {
                    board_press(&start, x, y, p[y * n + x]);
                }
            }
            CHECK(board_equals(&start, &target), "pattern %dx%d: solution does not match", n, n);
        }
    }
}

/* ランダムな面が指定の最短手数の範囲に入るか */
static void test_generate(void)
{
    static const uint8_t lo[] = {2, 3, 5, 7};
    static const uint8_t hi[] = {4, 6, 8, 10};
    uint8_t n;
    int trial;
    rng_seed(1);
    for (n = 3; n <= 6; n++) {
        for (trial = 0; trial < 200; trial++) {
            Board b;
            uint8_t moves = puzzle_generate(&b, n, lo[n - 3], hi[n - 3]);
            CHECK(moves >= lo[n - 3] && moves <= hi[n - 3], "%dx%d: generated %d", n, n, moves);
            CHECK(solver_min_moves(&b, NULL) == moves, "%dx%d: min mismatch", n, n);
            CHECK(!board_solved(&b), "%dx%d: generated solved board", n, n);
        }
    }
}

/* ステージの盤が表どおりの最短手数で、揃っていないこと */
static void test_stages(void)
{
    uint8_t stage;
    for (stage = 0; stage < STAGE_COUNT; stage++) {
        Board b;
        uint8_t i, moves;
        stage_load(&b, stage);
        CHECK(b.n == stage / STAGES_PER_WORLD + 3, "stage %d: size %d", stage, b.n);
        for (i = 0; i < b.n * b.n; i++) {
            CHECK(b.cell[i] < COLOR_COUNT, "stage %d: color %d", stage, b.cell[i]);
        }
        moves = solver_min_moves(&b, NULL);
        CHECK(moves == stage_min_moves[stage], "stage %d: min %d, table %d", stage, moves, stage_min_moves[stage]);
        CHECK(!board_solved(&b), "stage %d: already solved", stage);
    }
}

static void test_progress(void)
{
    Progress p;
    uint8_t s;
    progress_init(&p);
    CHECK(progress_world_open(&p, 0) && !progress_world_open(&p, 1), "only world 1 open at start");
    for (s = 0; s < 5; s++) {
        progress_clear(&p, s, s == 2);
    }
    CHECK(!progress_world_open(&p, 1), "world 2 needs all 6 stages");
    progress_clear(&p, 5, 0);
    CHECK(progress_world_open(&p, 1) && !progress_world_open(&p, 2), "world 2 opens after world 1");
    CHECK(progress_star(&p, 2) && !progress_star(&p, 3) && progress_star_count(&p) == 1, "stars");
    progress_clear(&p, 2, 0);
    CHECK(progress_star(&p, 2), "star stays after a non-perfect clear");
    progress_clear(&p, 23, 1);
    CHECK(progress_cleared(&p, 23) && progress_star(&p, 23) && progress_star_count(&p) == 2, "last stage");
    CHECK(!progress_all_cleared(&p), "not all cleared yet");
    for (s = 0; s < STAGE_COUNT; s++) {
        progress_clear(&p, s, 0);
    }
    CHECK(progress_all_cleared(&p) && progress_star_count(&p) == 2, "all cleared, stars unchanged");
}

static void test_levels(void)
{
    static const struct {
        uint16_t number;
        uint8_t n, lo, hi;
    } cases[] = {
        {1, 3, 2, 4}, {5, 3, 2, 4}, {6, 4, 3, 6}, {15, 4, 3, 6},
        {16, 5, 5, 8}, {30, 5, 5, 8}, {31, 6, 7, 10}, {999, 6, 7, 10},
    };
    unsigned i;
    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        Level l;
        level_for(cases[i].number, &l);
        CHECK(l.n == cases[i].n && l.lo == cases[i].lo && l.hi == cases[i].hi, "level %d", cases[i].number);
    }
}

static void test_records(void)
{
    uint16_t top[RECORD_COUNT] = {0, 0, 0};
    CHECK(records_add(top, 0) == RECORD_NONE, "zero is not a record");
    CHECK(records_add(top, 5) == 0, "first record");
    CHECK(records_add(top, 3) == 1, "second");
    CHECK(records_add(top, 9) == 0, "new best");
    CHECK(top[0] == 9 && top[1] == 5 && top[2] == 3, "order %d %d %d", top[0], top[1], top[2]);
    CHECK(records_add(top, 3) == RECORD_NONE, "tie with 3rd does not enter");
    CHECK(records_add(top, 4) == 2, "third");
    CHECK(top[0] == 9 && top[1] == 5 && top[2] == 4, "order after third");
}

static void test_save_format(void)
{
    SaveData d;
    save_reset(&d);
    CHECK(save_valid(&d), "fresh save is valid");
    CHECK(progress_star_count(&d.progress) == 0 && d.endless[0] == 0, "fresh save is empty");
    progress_clear(&d.progress, 3, 1);
    d.challenge[0] = 7;
    CHECK(!save_valid(&d), "changed without seal is invalid");
    save_seal(&d);
    CHECK(save_valid(&d), "sealed save is valid");
    d.magic[0] = 'X';
    save_seal(&d);
    CHECK(!save_valid(&d), "wrong magic is invalid");
    save_reset(&d);
    d.version = SAVE_VERSION + 1;
    save_seal(&d);
    CHECK(!save_valid(&d), "other version is invalid");
    memset(&d, 0xFF, sizeof d);
    CHECK(!save_valid(&d), "erased RAM is invalid");
}

static void test_save_decode(void)
{
    /* 版1の中身（magic, 版1, generation 9, クリア bit0・星 bit0, endless 12,5,0, challenge 3,0,0, 和） */
    uint8_t raw[SAVE_SLOT_SIZE];
    uint8_t v1[] = {'L', 'G', 'T', '3', 1, 9, 1, 0, 0, 1, 0, 0, 12, 0, 5, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0};
    SaveData d, fresh;
    uint8_t i, sum = 0;
    CHECK(sizeof(SaveData) <= SAVE_SLOT_SIZE, "save data fits in a slot");
    for (i = 0; i < sizeof v1 - 1; i++) {
        sum += v1[i];
    }
    v1[sizeof v1 - 1] = sum;
    memset(raw, 0xFF, sizeof raw);
    memcpy(raw, v1, sizeof v1);
    save_decode(raw, &d);
    CHECK(save_valid(&d) && d.version == SAVE_VERSION, "v1 is upgraded");
    CHECK(d.generation == 9 && progress_cleared(&d.progress, 0) && progress_star(&d.progress, 0), "v1 progress kept");
    CHECK(d.endless[0] == 12 && d.endless[1] == 5 && d.challenge[0] == 3 && d.pattern[0] == 0, "v1 records kept");
    raw[24]++;
    save_decode(raw, &d);
    CHECK(!save_valid(&d), "broken v1 is rejected");
    save_reset(&fresh);
    fresh.pattern[0] = 4;
    save_seal(&fresh);
    memcpy(raw, &fresh, sizeof fresh);
    save_decode(raw, &d);
    CHECK(save_valid(&d) && d.pattern[0] == 4, "v2 is read as is");
}

static void test_save_pick(void)
{
    SaveData a, b, bad;
    save_reset(&a);
    save_reset(&b);
    memset(&bad, 0xFF, sizeof bad);
    CHECK(save_pick(&bad, &bad) == SAVE_NONE, "both invalid");
    CHECK(save_pick(&a, &bad) == 0 && save_pick(&bad, &b) == 1, "only one valid");
    a.generation = 4;
    b.generation = 5;
    save_seal(&a);
    save_seal(&b);
    CHECK(save_pick(&a, &b) == 1 && save_pick(&b, &a) == 0, "newer generation wins");
    a.generation = 255;
    b.generation = 0;
    save_seal(&a);
    save_seal(&b);
    CHECK(save_pick(&a, &b) == 1, "generation wraps around");
    b.sum++;
    CHECK(save_pick(&a, &b) == 0, "half-written newer slot is ignored");
}

int main(void)
{
    srand(12345);
    test_press();
    test_3x3_exhaustive();
    test_random(4, 6, 300);
    test_random(5, 6, 200);
    test_random(6, 5, 100);
    test_unsolvable();
    test_generate();
    test_pattern_3x3_exhaustive();
    test_generate_pattern();
    test_stages();
    test_progress();
    test_levels();
    test_records();
    test_save_format();
    test_save_pick();
    test_save_decode();
    if (failures) {
        printf("%d failure(s)\n", failures);
        return 1;
    }
    printf("ok\n");
    return 0;
}
