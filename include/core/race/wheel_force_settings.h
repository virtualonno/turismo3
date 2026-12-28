#ifndef CORE_RACE_WHEEL_FORCE_SETTINGS_H
#define CORE_RACE_WHEEL_FORCE_SETTINGS_H

#include "core/race/engine_params.h"

struct ResponseSamples {
    CurveSamples base;
    unsigned char negativeX[4], negativeY[4], positiveX[4], positiveY[4];
    unsigned char scale, negativeScale, positiveScale, speedMode;
    unsigned char limits[8];
};

struct SpeedForceSettings {
    unsigned char driveLow, driveHigh, driveLimit, speedMaximum, speedBase, driveTail;
    unsigned char narrow, wide, wheelCoefficient, wheelLow, wheelHigh, wheelStart, wheelEnd, wheelMax;
    unsigned char axleScale, frontGain, frontLow, frontHigh, frontStart, frontEnd, frontMax, frontTail;
    unsigned char rearGain, rearLow, rearHigh, rearStart, rearEnd, rearMax;
    unsigned char motionGain, levelGain, levelDecay, motionDecay;
    unsigned char initial, lowSpeed, lowValue, highSpeed, highValue, highTail, response, responseTail;
};

struct WheelForceSettings {
    ResponseSamples front[4], rear[4], extra[4];
    SpeedForceSettings speed;
};

#endif
