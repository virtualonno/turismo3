#ifndef GT3_CORE_RACE_GAP_COMPENSATION_H
#define GT3_CORE_RACE_GAP_COMPENSATION_H

#include "core/race/dynamics_conductor.h"

struct GapCompensation {
    float penalty, penaltyStart, penaltyEnd;
    float boost, boostStart, boostEnd;
    float scale;

    void apply(CarStateSub *leader, CarStateSub *car, int laps, float distance);
    float gain(CarStateSub *car, int laps, float distance);
    float loss(CarStateSub *car, int laps, float distance);
};

struct RaceGapState {
    char header[172];
    GapCompensation settings;
};

#endif
