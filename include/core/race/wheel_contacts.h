#ifndef GT3_CORE_RACE_WHEEL_CONTACTS_H
#define GT3_CORE_RACE_WHEEL_CONTACTS_H

#include "core/race/car_physics.h"

struct SteeringAssistOptions {
    unsigned char reserved[173];
    unsigned char slipLow, slipHigh, gainLow, gainHigh;
    unsigned char reservedMode[4];
    unsigned char degrees, front, rear;
};

static inline const SteeringAssistOptions &steeringAssist() {
    return *(const SteeringAssistOptions *)&defaultCarOptions;
}

static inline int wheelSurface(const WheelState *wheel) {
    return wheel->surface;
}

#endif
