#ifndef GT3_CORE_SYSTEM_VU0_RANDOM_H
#define GT3_CORE_SYSTEM_VU0_RANDOM_H

// VU0 R-register pseudo random generator (hand-written VU0 macro code).
extern "C" {
void vu0RandomSeed(float seed);
float vu0Random(void);
}

#endif
