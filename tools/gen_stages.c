/* ステージ24面の盤を作り、src/stages_data.c を標準出力に書く。
   make stages で作り直す。面の最短手数は src/stages.c の stage_min_moves に従う。
   乱数の種を固定しているので、何度動かしても同じ面になる。 */
#include <stdio.h>
#include "../src/board.h"
#include "../src/puzzle.h"
#include "../src/rng.h"
#include "../src/stages.h"

int main(void)
{
    uint8_t stage, i;
    rng_seed(0x5EED);
    printf("/* tools/gen_stages.c が作ったファイル。手で直さない（make stages で作り直す）。 */\n");
    printf("#include \"stages.h\"\n\n");
    printf("/* 面ごとの盤。左上から行ごとに、0=赤 1=緑 2=青。 */\n");
    printf("const uint8_t stage_cells[STAGE_COUNT][BOARD_MAX_CELLS] = {\n");
    for (stage = 0; stage != STAGE_COUNT; stage++) {
        Board b;
        uint8_t n = STAGE_N(stage);
        uint8_t target = stage_min_moves[stage];
        /* 範囲を target ちょうどにして、合うまで作り直す */
        while (puzzle_generate(&b, n, target, target) != target) {
        }
        printf("    /* %d-%d  %dx%d  最短 %d 手 */\n    {", stage / STAGES_PER_WORLD + 1, stage % STAGES_PER_WORLD + 1, n, n, target);
        for (i = 0; i != n * n; i++) {
            printf("%s%d", i ? ", " : "", b.cell[i]);
        }
        printf("},\n");
    }
    printf("};\n");
    return 0;
}
