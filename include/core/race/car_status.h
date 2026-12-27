#ifndef GT3_CORE_RACE_CAR_STATUS_H
#define GT3_CORE_RACE_CAR_STATUS_H

#include "core/race/dynamics_conductor.h"

struct DriverState {
    DynamicsConductor *race;
    CarPhysics *car;
    unsigned char pad08[16];
    float rate, start, end;
    unsigned char pad24[0x94 - 36];
    float remaining, pad98, level, target, delta;
    short counter, timer;
};

#endif
