#include "progress.h"

void progress_init(Progress *p)
{
    uint8_t i;
    for (i = 0; i != 3; i++) {
        p->cleared[i] = 0;
        p->stars[i] = 0;
    }
}

static uint8_t bit(const uint8_t *bits, uint8_t i)
{
    return (bits[i >> 3] >> (i & 7)) & 1;
}

uint8_t progress_cleared(const Progress *p, uint8_t stage)
{
    return bit(p->cleared, stage);
}

uint8_t progress_star(const Progress *p, uint8_t stage)
{
    return bit(p->stars, stage);
}

void progress_clear(Progress *p, uint8_t stage, uint8_t perfect)
{
    uint8_t mask = (uint8_t)(1 << (stage & 7));
    p->cleared[stage >> 3] |= mask;
    if (perfect) {
        p->stars[stage >> 3] |= mask;
    }
}

uint8_t progress_world_open(const Progress *p, uint8_t world)
{
    uint8_t s;
    if (world == 0) {
        return 1;
    }
    for (s = 0; s != STAGES_PER_WORLD; s++) {
        if (!progress_cleared(p, (world - 1) * STAGES_PER_WORLD + s)) {
            return 0;
        }
    }
    return 1;
}

uint8_t progress_star_count(const Progress *p)
{
    uint8_t s, count = 0;
    for (s = 0; s != STAGE_COUNT; s++) {
        count += progress_star(p, s);
    }
    return count;
}

uint8_t progress_all_cleared(const Progress *p)
{
    uint8_t s;
    for (s = 0; s != STAGE_COUNT; s++) {
        if (!progress_cleared(p, s)) {
            return 0;
        }
    }
    return 1;
}
