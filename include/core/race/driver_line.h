#ifndef GT3_CORE_RACE_DRIVER_LINE_H
#define GT3_CORE_RACE_DRIVER_LINE_H

#include "core/race/dynamics_conductor.h"

struct LineTuning : DriverLineTuning {
    float downforce;
};

struct DriverLine {
    DynamicsConductor *conductor;
    CarPhysics *car;
    PitLane *lane;
    LineTuning tuning;
    unsigned char steerMode;
    unsigned char index, point, previousType, type, pitGuided, previous;
    unsigned char pad87;
    unsigned short curveFrames;
    unsigned char pad8a[2];
    float previousSpeed, speed;
    float transition;
    signed char lineAdjustment, speedAdjustment;
    short laneTimer;
    float value, throttle, brake;
    unsigned char command, pada9;
    short hold;
    signed char gear, forceGear, padae, maneuver;
    float caution;
    signed char ahead, blockedLeft, blockedRight, nearLeft, nearRight;
    unsigned char clearTail[3];

    void approach(float target);

    void bind(DynamicsConductor *owner, CarPhysics *vehicle);
};

#endif
