#include "core/race/dynamics_conductor.h"
#include <string.h>
#include "core/race/gap_compensation.h"
#include <new>
#include "core/system/unit_arena_64.h"

struct BattleGapSettings {
    char prefix[172];
    float penalty, penaltyStart, penaltyEnd;
    float boost, boostStart, boostEnd;
    float scale;
    char reserved[0xe340 - 200];
    unsigned char limits[64];
};

void measureRaceGap(DynamicsConductor *race, CarStateSub *a, CarStateSub *b, int *laps, float *distance);

void loadBattleGaps(BattleGapSettings *settings, int enabled) {
    if (enabled) {
        unsigned char *limits = settings->limits;
        settings->penaltyStart = limits[37];
        settings->penaltyEnd = limits[38] * 10.0f;
        settings->penalty = limits[36] * 0.01f;
        settings->boostStart = limits[41];
        settings->boostEnd = limits[42] * 10.0f;
        settings->boost = limits[40] * 0.01f;
        int scale = limits[32];
        if (!scale) scale = 100;
        settings->scale = scale * 0.01f;
    } else {
        settings->penaltyStart = 0.0f;
        settings->penaltyEnd = 0.0f;
        settings->penalty = 0.0f;
        settings->boostStart = 0.0f;
        settings->boostEnd = 0.0f;
        settings->boost = 0.0f;
        settings->scale = 1.0f;
    }
}

void GapCompensation::apply(CarStateSub *, CarStateSub *car, int laps, float distance) {
    float factor;
    if (car->pitFlags & 16 || laps < 0) factor = 1.0f;
    else if (laps > 0 || distance >= boostEnd) factor = boost + 1.0f;
    else if (distance > boostStart)
        factor = boost * ((distance - boostStart) / (boostEnd - boostStart)) + 1.0f;
    else factor = 1.0f;
    car->timeScale = factor;
}

void compensatePair(DynamicsConductor *race, CarStateSub *a, CarStateSub *b) {
    RaceGapState *state = (RaceGapState *)race;
    if (state->settings.boost != 0.0f) {
        int laps;
        float gap;
        measureRaceGap(race, a, b, &laps, &gap);
        state->settings.apply(a, b, laps, gap);
        state->settings.apply(b, a, -laps, -gap);
    }
}

float GapCompensation::gain(CarStateSub *car, int laps, float distance) {
    if (car->pitFlags & 16) return 1.0f;
    float factor;
    if (laps > 0 || distance >= boostEnd) factor = boost + 1.0f;
    else if (distance > boostStart)
        factor = boost * ((distance - boostStart) / (boostEnd - boostStart)) + 1.0f;
    else factor = 1.0f;
    return factor;
}

float GapCompensation::loss(CarStateSub *, int laps, float distance) {
    float factor;
    if (laps > 0 || distance >= penaltyEnd) factor = 1.0f - penalty;
    else if (distance > penaltyStart)
        factor = 1.0f - penalty * ((distance - penaltyStart) / (penaltyEnd - penaltyStart));
    else factor = 1.0f;
    return factor;
}

float compensateCar(DynamicsConductor *race, CarStateSub *a, CarStateSub *b, float scale) {
    RaceGapState *state = (RaceGapState *)race;
    float factor = 1.0f;
    if (!b->isFinished) {
        int laps;
        float gap;
        measureRaceGap(race, a, b, &laps, &gap);
        int behind;
        if (laps > 0) behind = 1;
        else if (laps < 0) behind = 0;
        else if (gap > 0.0f) behind = 1;
        else behind = 0;
        if (behind) {
            if (state->settings.boost != 0.0f) factor = state->settings.gain(b, laps, gap);
        } else if (state->settings.penalty != 0.0f) factor = state->settings.loss(b, -laps, -gap);
    }
    factor *= scale;
    if (sharedBoostCap && factor > 1.3f) factor = 1.3f;
    b->timeScale = factor * state->settings.scale;
    return factor;
}

extern "C" {

void updateCarStep(CarPhysics *car) {
    CarStateSub *state = &car->state;
    car->distanceScale = state->timeScale * (1.0f / raceFramesPerSecond);
    state->inverseStep = (float)raceFramesPerSecond / state->timeScale;
}

}
