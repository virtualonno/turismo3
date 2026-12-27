#ifndef GT3_CORE_RACE_FRAME_SAMPLES_H
#define GT3_CORE_RACE_FRAME_SAMPLES_H

#include "core/race/dynamics_conductor.h"

struct WheelSamples {
    unsigned char header[3780];
    float timeOffset;
    CarControl control;
    CarStateSub state;
    unsigned char contactsAndPose[5652 - 3972 - sizeof(CarStateSub)];
    float nextOffset[4], nextRotation[4];
};

#endif
