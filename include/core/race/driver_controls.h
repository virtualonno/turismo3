#ifndef GT3_CORE_RACE_DRIVER_CONTROLS_H
#define GT3_CORE_RACE_DRIVER_CONTROLS_H

#include "core/race/car_physics.h"

struct DriverControls {
    DynamicsConductor *race;
    CarPhysics *car;
    char pad[123];
    unsigned char mode;
    char modeTail[8];
    float limit, target;
    char targetTail[8];
    float steer, throttle, brake;
    unsigned char command, reserved;
    short hold;
    signed char gear, forceGear;
    short gearTail;
    float caution;
};

#endif
