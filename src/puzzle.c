#include "puzzle.h"
#include "rng.h"
#include "solver.h"

#define MAX_TRIES 30

uint8_t puzzle_generate(Board *b, uint8_t n, uint8_t lo, uint8_t hi)
{
    uint8_t tries, k, steps, moves;
    for (tries = 0;; tries++) {
        board_fill(b, n, rng_below(COLOR_COUNT));
        steps = lo + rng_below(hi - lo + 1);
        for (k = 0; k != steps; k++) {
            board_press(b, rng_below(n), rng_below(n), 2);
        }
        moves = solver_min_moves(b, 0);
        if (moves >= lo && moves <= hi) {
            return moves;
        }
        if (tries >= MAX_TRIES && moves != 0) {
            return moves;
        }
    }
}

uint8_t puzzle_generate_pattern(Board *start, Board *target, uint8_t n, uint8_t lo, uint8_t hi)
{
    uint8_t tries, k, steps, moves;
    for (tries = 0;; tries++) {
        target->n = n;
        for (k = 0; k != n * n; k++) {
            target->cell[k] = rng_below(COLOR_COUNT);
        }
        if (board_solved(target)) {
            continue;
        }
        *start = *target;
        steps = lo + rng_below(hi - lo + 1);
        for (k = 0; k != steps; k++) {
            board_press(start, rng_below(n), rng_below(n), 2);
        }
        moves = solver_min_moves_to(start, target, 0);
        if (moves >= lo && moves <= hi) {
            return moves;
        }
        if (tries >= MAX_TRIES && moves != 0) {
            return moves;
        }
    }
}
