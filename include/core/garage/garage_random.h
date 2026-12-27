#ifndef GT3_CORE_GARAGE_GARAGE_RANDOM_H
#define GT3_CORE_GARAGE_GARAGE_RANDOM_H

#include "gt3/edition.h"

/* The garage draws from its own generator so that the sequence can be kept in
   the save data. */
struct GarageRandomSet {
    unsigned seed, initial;
    GarageRandomSet();
    void reseed();
};

void shuffleGarageRandom(void);
void advanceGarageRandom(int steps);
static inline void stepGarageRandomIfSupported() {
#if GT3_GARAGE_RANDOM_STREAM
    advanceGarageRandom(1);
#endif
}
static inline void shuffleGarageRandomIfSupported() {
#if GT3_GARAGE_RANDOM_STREAM
    shuffleGarageRandom();
#endif
}
float garageRandomAt(int step);
unsigned garageRandomSeed(void);
void setGarageRandomSeed(unsigned value);

/* COP0 Random, which the processor decrements every instruction. */
static inline unsigned int processorRandom() {
    unsigned int value;
    __asm__ __volatile__("mfc0 %0, $1" : "=r"(value));
    return value;
}

#endif
