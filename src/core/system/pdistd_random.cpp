#include "core/system/pdistd_random.h"

namespace pdistd {

struct RandomSeed {
    unsigned int value;
    RandomSeed(unsigned int initial) : value(initial) {}
};

static RandomSeed s_defaultSeed(0x87654321u);

int randInt() {
    return (int)(randFloat01(&s_defaultSeed.value) * 2147483648.0f);
}

float randFloat() {
    return randFloat01(&s_defaultSeed.value);
}

unsigned int nextRandom(unsigned int *seed) {
    unsigned int v = *seed * 17u + 17u;
    *seed = v;
    return v ^ ((v << 16) | (v >> 16));
}

float randFloat12(unsigned int *seed) {
    union {
        unsigned int u;
        float f;
    } bits;
    bits.u = (nextRandom(seed) & 0x007fffffu) | 0x3f800000u;
    return bits.f;
}

float randFloat01(unsigned int *seed) {
    return randFloat12(seed) - 1.0f;
}

float randRange(unsigned int *seed, float lo, float hi) {
    return randFloat01(seed) * (hi - lo) + lo;
}

bool randChance(unsigned int *seed, float probability) {
    return randFloat01(seed) < probability;
}

} // namespace pdistd
