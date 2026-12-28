#ifndef CORE_RACE_RACE_LIMITS_H
#define CORE_RACE_RACE_LIMITS_H

struct RaceLimits {
    unsigned char laps;
    unsigned char finishOption;
    unsigned char modeValue;
    unsigned char powerBonusStep;
    unsigned char tireGrip[2][4]; /* front and rear percent, by drive layout */
    unsigned char pitGrip[4];
    unsigned char pitPower[4];
    unsigned char pitBrake[4];
    signed char pitSpeed[4];
    unsigned char pitSpeedTail[4];
    unsigned char gapScalePercent;
    unsigned char gapScalePad;
    unsigned char battleFinishFlag;
    unsigned char battleFinishPad;
    unsigned char penaltyPercent;
    unsigned char penaltyStart;
    unsigned char penaltyEndTens;
    unsigned char penaltyPad;
    unsigned char boostPercent;
    unsigned char boostStart;
    unsigned char boostEndTens;
    unsigned char boostPad;
    unsigned char maxTireWear;
    unsigned char maxTireLoss;
    unsigned char pitWearThreshold;
    unsigned char freshWear;
    unsigned char freshLoss;
    unsigned char warmWear;
    unsigned char warmLoss;
    unsigned char wornWear;
    unsigned char wornLoss;
    unsigned char wearStateTail[3];
    int mode() const { return modeValue; }
    unsigned short minutes;
    short startOffset;
    unsigned char tail[4];
};

#endif
