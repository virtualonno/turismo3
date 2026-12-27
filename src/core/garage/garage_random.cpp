#include "core/garage/garage_random.h"
#include "gt3/edition.h"
#include "core/system/pdistd_random.h"

// Japan has no generator of its own for the garage.
#if GT3_GARAGE_RANDOM_STREAM
static GarageRandomSet garageRandom;

GarageRandomSet::GarageRandomSet() : seed(0x87654321u), initial(0) {
    reseed();
}

void GarageRandomSet::reseed() {
    initial = seed = processorRandom();
    pdistd::nextRandom(&seed);
}

void shuffleGarageRandom() {
    int steps = static_cast<int>(processorRandom() + pdistd::randInt()) % 13;
    advanceGarageRandom(steps > 0 ? steps : 1);
}

void advanceGarageRandom(int steps) {
    while (steps > 0) {
        pdistd::nextRandom(&garageRandom.seed);
        --steps;
    }
}

float garageRandomAt(int step) {
    advanceGarageRandom(step - 1);
    return pdistd::randFloat01(&garageRandom.seed);
}

unsigned garageRandomSeed() { return garageRandom.seed; }

void setGarageRandomSeed(unsigned value) { garageRandom.seed = value; }
#endif
