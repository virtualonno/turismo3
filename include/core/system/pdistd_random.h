#ifndef GT3_CORE_SYSTEM_PDISTD_RANDOM_H
#define GT3_CORE_SYSTEM_PDISTD_RANDOM_H

namespace pdistd {

int randInt();
float randFloat();
unsigned int nextRandom(unsigned int *seed);
float randFloat12(unsigned int *seed);
float randFloat01(unsigned int *seed);
float randRange(unsigned int *seed, float lo, float hi);
bool randChance(unsigned int *seed, float probability);

} // namespace pdistd

#endif
