#ifndef GT3_CORE_RACE_CAR_STATUS_H
#define GT3_CORE_RACE_CAR_STATUS_H

#include "core/race/dynamics_conductor.h"

struct DriverState {
    DynamicsConductor *race;
    CarPhysics *car;
    unsigned char stateHeader[16];
    float rate, start, end;
    unsigned char stateBody[0x94 - 36];
    float remaining, remainingPad, level, target, delta;
    short counter, timer;
};

#endif
