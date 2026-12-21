#include "rng.h"

static uint16_t state = 1;

void rng_seed(uint16_t seed)
{
    state = seed ? seed : 1;
}

uint16_t rng_next(void)
{
    uint16_t x = state;
    x ^= x << 7;
    x ^= x >> 9;
    x ^= x << 8;
    state = x;
    return x;
}

uint8_t rng_below(uint8_t n)
{
    return (uint8_t)((rng_next() >> 4) % n);
}
