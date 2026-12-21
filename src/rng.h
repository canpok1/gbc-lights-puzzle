#ifndef RNG_H
#define RNG_H

#include <stdint.h>

/* 乱数（xorshift 16bit）。seed に 0 を渡すと 1 にする。 */
void rng_seed(uint16_t seed);
uint16_t rng_next(void);
/* 0 以上 n 未満の乱数。 */
uint8_t rng_below(uint8_t n);

#endif
