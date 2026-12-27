#include "core/race/car_physics.h"
#include "core/system/unit_arena_64.h"
#include <new>

void updateWheelLoads(CarPhysics *car) {
    CarStateSub *state = &car->state;
#if GT3_WHEEL_LOAD_PIT_INPUT_GUARD
    if (state->driverKind == 1 || state->driverKind == 2 || state->pitState != 0) {
        car->tail.rumbleLarge = 0;
        car->tail.rumbleSmall = 0;
        return;
    }
#endif
    float slip0 = state->wheels[0].slipInput;
    float slip1 = state->wheels[1].slipInput;
    float total = 0.0f;
    float dampSum = 0.0f;
    float curbSum = 0.0f;
    float minTotal = 0.0f;
    float load0 = (slip0 * slip0 + slip1 * slip1) * 0.5f + 0.1f;
    load0 *= state->wheels[0].driveForce + state->wheels[1].driveForce;
    if (load0 < 0.0f) {
        load0 = -load0;
    }
    load0 *= 0.00065039063f;
    if (load0 > 0.333f) {
        load0 = 0.333f;
    }
    float load1 = state->wheels[0].sideForce + state->wheels[1].sideForce;
    load1 /= 19600.0f;
    load1 *= load1;
    if (load1 > 0.333f) {
        load1 = 0.333f;
    }
    total = load0 + load1;
    if (state->curbRumbleBase > 0.0f) {
        minTotal = state->curbRumbleBase * 8.0f + 0.25f;
    }
    for (int i = 0; i < 4; ++i) {
        WheelState *wheel = &state->wheels[i];
        if (state->stationaryHold == 0) {
            float damp = wheel->dampingForce;
            if (damp > 0.0f) {
                damp /= 19600.0f;
                if (damp > 1.0f) {
                    damp = 1.0f;
                }
                dampSum += damp;
            }
            if (i < 2 && wheel->surface == 1) {
                float curb = (wheel->load / 2940.0f) * (state->vx * 0.015625f);
                if (curb < 0.0f) {
                    curb = -curb;
                }
                if (curb > 0.25f) {
                    curb = 0.25f;
                }
                curbSum += curb;
            }
        }
    }
    float out = dampSum + curbSum;
    if (out < total) {
        out = total;
    }
    if (out < minTotal) {
        out = minTotal;
    }
    int level = (int)(out * 256.0f);
    if (level >= 128) {
        level = 127;
    }
    car->tail.rumbleLarge = (unsigned char)level;
}
