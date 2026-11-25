#include <stdlib.h>
#include <stdint.h>

#define RAND_DEFAULT_SEED 0x82610128

static uint32_t rand_state = RAND_DEFAULT_SEED;

void srand(uint32_t seed){
    rand_state = seed ? seed : RAND_DEFAULT_SEED;
}

int rand(void){
    uint32_t x = rand_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rand_state = x;
    return (int)(x >> 17);
}