#include "ee_hw.h"

int menuSeed = 0;

void seedMenuRandom(int seed) {
    menuSeed = seed;
}

/* A linear congruential value in [1, 2): random mantissa bits under exponent zero. */
float menuRandom12() {
    menuSeed = menuSeed * 0x5d588b65 + 1;
    return ee_mtc1_u32_nv((menuSeed & 0x7fffff) | 0x3f800000);
}

float menuRandom(float low, float high) {
    return (menuRandom12() - 1.0f) * (high - low) + low;
}

int menuRandomChance(float probability) {
    return menuRandom12() < probability + 1.0f;
}
