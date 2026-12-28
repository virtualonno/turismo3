#include "core/race/dynamics_conductor.h"

extern "C" void *memset(void *dst, int value, unsigned int size);

struct RaceLimitsSource {
    unsigned char recordHeader[408];
    unsigned char laps;
    unsigned char finishOption;
    unsigned char modeValue;
    unsigned char modePad;
    unsigned char tireGrip[2][4];
    unsigned char pitGrip[4];
    unsigned char pitPower[4];
    unsigned char pitBrake[4];
    signed char pitSpeed[4];
    unsigned char gapScalePercent;
    unsigned char gapScalePad;
    unsigned char battleFinishFlag;
    unsigned char penaltyPercent;
    unsigned char penaltyStart;
    unsigned char penaltyEndTens;
    unsigned char boostStart;
    unsigned char boostEndTens;
    unsigned char boostPercent;
    unsigned char maxTireWear;
    unsigned char maxTireLoss;
    unsigned char pitWearThreshold;
    unsigned char freshWear;
    unsigned char freshLoss;
    unsigned char wornWear;
    unsigned char wornLoss;
    unsigned char wearTail[484 - 452];
    unsigned char minutes;
    unsigned char minutesPad;
    unsigned short startOffset;
};

struct RaceLimitsContainer {
    unsigned char orgHeader[24];
    RaceLimitsSource *source;
};

extern "C" void loadRaceLimits(RaceLimits *limits, RaceLimitsContainer *container) {
    memset(limits, 0, sizeof(*limits));
    limits->laps = container->source->laps;
    limits->finishOption = container->source->finishOption;
    limits->modeValue = container->source->modeValue;
    int divisor = 10;
    limits->powerBonusStep = 0 / divisor;
    limits->minutes = container->source->minutes;
    limits->startOffset = container->source->startOffset;
    limits->tireGrip[0][0] = container->source->tireGrip[0][0];
    limits->tireGrip[0][1] = container->source->tireGrip[0][1];
    limits->tireGrip[0][2] = container->source->tireGrip[0][2];
    limits->tireGrip[0][3] = container->source->tireGrip[0][3];
    limits->tireGrip[1][0] = container->source->tireGrip[1][0];
    limits->tireGrip[1][1] = container->source->tireGrip[1][1];
    limits->tireGrip[1][2] = container->source->tireGrip[1][2];
    limits->tireGrip[1][3] = container->source->tireGrip[1][3];
    limits->pitGrip[0] = container->source->pitGrip[0];
    limits->pitGrip[1] = container->source->pitGrip[1];
    limits->pitGrip[2] = container->source->pitGrip[2];
    limits->pitGrip[3] = container->source->pitGrip[3];
    limits->pitPower[0] = container->source->pitPower[0];
    limits->pitPower[1] = container->source->pitPower[1];
    limits->pitPower[2] = container->source->pitPower[2];
    limits->pitPower[3] = container->source->pitPower[3];
    limits->pitBrake[0] = container->source->pitBrake[0];
    limits->pitBrake[1] = container->source->pitBrake[1];
    limits->pitBrake[2] = container->source->pitBrake[2];
    limits->pitBrake[3] = container->source->pitBrake[3];
    limits->pitSpeed[0] = container->source->pitSpeed[0];
    limits->pitSpeed[1] = container->source->pitSpeed[1];
    limits->pitSpeed[2] = container->source->pitSpeed[2];
    limits->pitSpeed[3] = container->source->pitSpeed[3];
    limits->gapScalePercent = container->source->gapScalePercent;
    limits->battleFinishFlag = container->source->battleFinishFlag;
    limits->penaltyPercent = container->source->penaltyPercent;
    limits->penaltyStart = container->source->penaltyStart;
    limits->penaltyEndTens = container->source->penaltyEndTens;
    limits->boostPercent = container->source->boostPercent;
    limits->boostStart = container->source->boostStart;
    limits->boostEndTens = container->source->boostEndTens;
    limits->maxTireWear = container->source->maxTireWear;
    limits->maxTireLoss = container->source->maxTireLoss;
    limits->pitWearThreshold = container->source->pitWearThreshold;
    limits->freshWear = container->source->freshWear;
    limits->freshLoss = container->source->freshLoss;
    limits->wornWear = container->source->wornWear;
    limits->wornLoss = container->source->wornLoss;
    if (limits->maxTireWear != 0) {
        limits->warmLoss = 0;
        limits->warmWear = 4;
    }
}
