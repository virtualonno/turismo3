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
    unsigned char pad1c[4];
    unsigned char gapScalePercent;
    unsigned char pad21;
    unsigned char battleFinishFlag;
    unsigned char pad23;
    unsigned char penaltyPercent;
    unsigned char penaltyStart;
    unsigned char penaltyEnd10;
    unsigned char pad27;
    unsigned char boostPercent;
    unsigned char boostStart;
    unsigned char boostEnd10;
    unsigned char pad2b;
    unsigned char maxTireWear;
    unsigned char maxTireLoss;
    unsigned char pitWearThreshold;
    unsigned char freshWear;
    unsigned char freshLoss;
    unsigned char warmWear;
    unsigned char warmLoss;
    unsigned char wornWear;
    unsigned char wornLoss;
    unsigned char pad35[3];
    int mode() const { return modeValue; }
    unsigned short minutes;
    short startOffset;
    unsigned char tail[4];
};

#endif
