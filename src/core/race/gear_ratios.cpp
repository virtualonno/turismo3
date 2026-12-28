#include "core/race/car_physics.h"
#include "core/system/unit_arena_64.h"

// How the ratios of a five, six and seven speed box follow each other, for a low and a high top speed.
struct GearProgression {
    unsigned char step[2], growth[2], top[2];
};
static GearProgression gearSpreads[3] = {
    { { 155, 165 }, { 188, 190 }, { 190, 200 } },
    { { 165, 175 }, { 190, 192 }, { 190, 200 } },
    { { 170, 180 }, { 192, 194 }, { 190, 200 } },
};

void CarEngineSpec::calculateRatios(int speed, short *out, int manual) {
    unsigned char type, axle;
    float split, torque, radius, width, sidewall;
    if (manual) autoGearing = 0;
    driveType(&type, &axle, &split, &torque);
    tireDimensions(axle, &radius, &width, &sidewall);
    int i = gearCount;
    int count = i;
    if (i < 5) i = 5;
    const GearProgression *spread = &gearSpreads[i - 5];
    float top = speed * (1.0f / 3.6f);
    float t = (speed - 150) / 250.0f;
    float final = (float)finalDrive * 0.001;
    float low, high;
    low = 200.0f / spread->step[1];
    high = 200.0f / spread->step[0];
    float step = low + t * (high - low);
    low = 200.0f / spread->growth[1];
    high = 200.0f / spread->growth[0];
    float growth = low + t * (high - low);
    low = 200.0f / spread->top[1];
    high = 200.0f / spread->top[0];
    float topScale = low + t * (high - low);
    float ratio = redlineHundreds * 100 * 0.10471976f * radius / top;
    ratio /= final;
    for (i = count; i > 0; --i) {
        if (i == 1) ratio *= topScale;
        out[i] = (int)(ratio * 1000.0f);
        ratio *= step;
        step *= growth;
    }
    out[0] = (out[1] * 3 + out[2]) / 4;
}

void gearRatioLimits(int count, short *ratios, short *low, short *high) {
    high[1] = ratios[1] * 9 / 8;
    for (int i = 1; i < count; ++i) {
        low[i] = (ratios[i] * 2 + ratios[i + 1]) / 3;
        high[i + 1] = (ratios[i] + ratios[i + 1] * 2) / 3;
    }
    low[count] = ratios[count] * 7 / 8;
    low[0] = ratios[0] * 7 / 8;
    high[0] = ratios[0] * 9 / 8;
}

void CarEngineSpec::ratioLimits(int speed, int finalRatio, short *low, short *high) {
    short gears[8];
    short saved = finalDrive;
    finalDrive = finalRatio;
    calculateRatios(speed, gears, 0);
    gearRatioLimits(gearCount, gears, low, high);
    finalDrive = saved;
}

#include <new>
