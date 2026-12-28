#include "core/race/dynamics_conductor.h"
#include "core/race/state_fields.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"

extern "C" unsigned char *resolveCourseData(DynamicsConductor **race, int type, unsigned index);

struct DriverAdjustment {
    float initial, speed;
    unsigned char settings[100];
    float weight;
};

struct DriverLineState {
    unsigned char header[12];
    DriverAdjustment adjustment;
};

void initDriverLineState(CarControl *control, unsigned index, int type) {
    struct SlotFlags *raw = (struct SlotFlags *)(resolveCourseData(&control->conductor, type, index));
    DriverLineTuning *t = &control->tuning;
    DriveForceParams *d = &t->drive;
    t->steerRate = (raw->prefix[3] * 5) * 0.01f;
    t->lookAheadNear = raw->prefix[7];
    t->lookAheadFar = raw->prefix[8];
    t->invSpeedScale = 1.0f / ((raw->prefix[6] * 2) * 0.2777778f);
    t->weight = 1.0f;
    t->initial = 100.0f / raw->prefix[0];
    t->speed = raw->prefix[1] * 0.01f;
    t->speedBias = (raw->prefix[2] - 100) * 0.2777778f;
    t->excessThrottleScale = raw->prefix[4] * 0.01f;
    t->excessBrakeScale = raw->prefix[5] * 0.01f;
    t->frontGripBias = raw->prefix[14] * 0.01f;
    t->sustainedCurveBoost = raw->prefix[15] * 0.2777778f;
    t->steerStepRate = (raw->prefix[16] * 10) * 0.017453292f;
    t->sustainedCurveFrames = raw->prefix[17] * 10;
    int speedKmh = raw->prefix[18];
    if (speedKmh == 0) {
        speedKmh = 80;
    }
    t->pitLaneSpeed = speedKmh * 0.2777778f;

    unsigned int bits = raw->prefix[19];
    d->brakeRate = raw->prefix[9] * 0.01f;
    d->brakeThreshold = raw->prefix[10] * 0.01f;
    d->brakeCutScale = raw->prefix[20] * 0.01f;
    if (bits & 1) {
        d->flags[0] = 1;
    } else {
        d->flags[0] = 0;
    }
    d->flags[1] = (bits >> 1) & 1;
    d->flags[2] = (bits >> 2) & 1;
    d->flags[3] = (bits >> 3) & 1;
    unsigned int m0 = *(unsigned int *)d->flags;
    d->oversteerBrakeActive = ((m0 & 0xffff) != 0 && d->brakeRate != 0.0f);
    d->oversteerCutActive = ((m0 & 0xffff0000) != 0 && d->brakeCutScale != 0.0f);

    d->throttleRate = raw->prefix[21] * 0.01f;
    d->throttleThreshold = raw->prefix[22] * 0.01f;
    d->throttleCutScale = raw->prefix[23] * 0.01f;
    d->understeerFlags[0] = (bits >> 4) & 1;
    d->understeerFlags[1] = (bits >> 5) & 1;
    d->understeerFlags[2] = (bits >> 6) & 1;
    d->understeerFlags[3] = (bits >> 7) & 1;
    unsigned int m1 = *(unsigned int *)d->understeerFlags;
    d->understeerBrakeActive = ((m1 & 0xffff) != 0 && d->throttleRate != 0.0f);
    d->understeerCutActive = ((m1 & 0xffff0000) != 0 && d->throttleCutScale != 0.0f);

    d->tractionSlipSlope = raw->prefix[11] * 0.1f;
    d->tractionSlipThreshold = raw->prefix[12] * 0.01f;
    d->tractionGain = raw->prefix[13] * 0.1f;
    unsigned char ratioPct = raw->prefix[24];
    if (ratioPct == 100 || ratioPct == 0) {
        d->tractionGripScale = 1.0f;
    } else {
        d->tractionGripScale = ratioPct * 0.01f;
    }
}

void applyPitDriveAdjust(CarControl *control, int index) {
    DynamicsConductor *cond = control->conductor;
    DriverLineTuning *t = &control->tuning;
    RaceLimits *limits = &cond->limits;
    int grip = limits->pitGrip[index];
    if (grip == 0) {
        grip = 100;
    }
    int power = limits->pitPower[index];
    if (power == 0) {
        power = 100;
    }
    int brake = limits->pitBrake[index];
    int speed = limits->pitSpeed[index];
    if (grip > 100) {
        grip = 100;
    }
    if (brake == 0) {
        brake = 100;
    }
    if (cond->isReplay == 2) {
        CarStateSub *s = &control->car->state;
        if (s->driverKind == 2) {
            int carIdx = s->carIndex;
            brake -= (carIdx % 2) * 4;
            power -= (carIdx % 3) * 7;
            speed -= ((carIdx * 7) % 5) * 2;
            t->steerRate *= (((carIdx + 1) % 3 - 1) * 3 + 100) * 0.01f;
        }
    }
    if (grip != 100) {
        t->weight = grip * 0.01f;
    }
    if (power != 100) {
        t->initial *= 100.0f / power;
    }
    if (brake != 100) {
        t->speed *= brake * 0.01f;
    }
    if (speed != 0) {
        t->speedBias += speed * 0.2777778f;
    }
}

void reducePitSpeed(DriverLineState *line) {
    DriverAdjustment *adjustment = &line->adjustment;
    adjustment->speed *= 0.8f;
    adjustment->weight = 0.5f;
}

// A normal race entry keeps the tuning as loaded.
void applyRaceDriveAdjust(CarControl *control) {}

extern "C" void pitEventHook(void) {
}

void updateRatio(float *dst, const float *src) {
    dst[0x7c / 4] = (src[0xe64 / 4] + src[0xe68 / 4]) / src[0xe50 / 4];
}
