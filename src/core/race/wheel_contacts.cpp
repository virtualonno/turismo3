#include "core/race/car_physics.h"
#include "core/graphics/scene_light.h"
#include "core/race/r5900_math.h"
#include "core/race/wheel_contacts.h"
#include "core/system/unit_arena_64.h"
#include <new>

unsigned long long conductorIsLinkedCourse(unsigned);

void WheelState::addLevel(float amount) {
    brakeLevel += amount;
    if (brakeLevel > 1.0f)
        brakeLevel = 1.0f;
}

int hasCount30(const unsigned short *p) {
    return p[0x30 / 2] != 0;
}

void applyWheelAssists(CarStateSub *state, CarParamsSub *params, DriveForceParams *assist,
                       float *wheelTorque, int enabled)
    __asm__("applyWheelAssists__FP11CarStateSubP12CarParamsSubP17WheelAssistParamsPfi");

void applyWheelAssists(CarStateSub *state, CarParamsSub *params, DriveForceParams *assist,
                       float *wheelTorque, int enabled) {
    for (int i = 0; i < 4; ++i) {
        wheelTorque[i] *= params->downforceOffset[i >> 1];
    }
    if (!enabled) {
        return;
    }
    int active = 0;
    int inside = 1;
    float frontVal = state->understeerAmount;
    float rearVal = state->oversteerAmount;
    if (state->yawRate > 0.0f) {
        inside = 0;
    }
    int outside = 1 - inside;
    if (state->f_42c == 0.0f) {
        if (assist->oversteerBrakeActive) {
            float amt = (rearVal - assist->brakeThreshold) * assist->brakeRate;
            if (amt > 0.0f) {
                active = 1;
                if (assist->flags[0]) {
                    state->wheels[outside].addLevel(amt);
                }
                if (assist->flags[1]) {
                    state->wheels[outside + 2].addLevel(amt);
                }
            }
        }
        if (state->f_428 == 0.0f && assist->understeerBrakeActive) {
            float amt = (frontVal - assist->throttleThreshold) * assist->throttleRate;
            if (amt > 0.0f) {
                if (assist->understeerFlags[0]) {
                    state->wheels[inside].addLevel(amt);
                }
                if (assist->understeerFlags[1]) {
                    state->wheels[inside + 2].addLevel(amt);
                }
            }
        }
    } else {
        if (assist->oversteerCutActive) {
            float scale = 1.0f - (rearVal - 0.1f) * assist->brakeCutScale;
            if (scale < 0.0f) {
                scale = 0.0f;
            }
            if (scale < 1.0f) {
                active = 1;
                if (assist->flags[2]) {
                    wheelTorque[inside] *= scale;
                    state->wheels[inside].brakeLevel *= scale;
                }
                if (assist->flags[3]) {
                    wheelTorque[inside + 2] *= scale;
                    state->wheels[inside + 2].brakeLevel *= scale;
                }
            }
        }
        if (assist->understeerCutActive) {
            float scale = 1.0f - (frontVal - 0.1f) * assist->throttleCutScale;
            if (scale < 0.0f) {
                scale = 0.0f;
            }
            if (scale < 1.0f) {
                if (assist->understeerFlags[2]) {
                    wheelTorque[outside] *= scale;
                    state->wheels[outside].brakeLevel *= scale;
                }
                if (assist->understeerFlags[3]) {
                    wheelTorque[outside + 2] *= scale;
                    state->wheels[outside + 2].brakeLevel *= scale;
                }
            }
        }
    }
    if (active) {
        state->asmAssistState = 2;
    } else if (hasCount30((const unsigned short *)assist)) {
        state->asmAssistState = 1;
    }
}

extern "C" void applyTireForces(CarPhysics *car, DriveForceParams *assist, int enabled) {
    CarParamsSub *params = &car->params;
    CarStateSub *state = &car->state;
    if (conductorIsLinkedCourse((unsigned)car->conductor)) {
        if (steeringAssist().degrees) {
            float limit = steeringAssist().degrees * 0.017453292f;
            float angle = state->steerAngle;
            if (angle < 0.0f) angle = -angle;
            if (angle >= limit) angle = 1.0f;
            else angle /= limit;
            float front = 1.0f - angle * (steeringAssist().front * 0.01f);
            float rear = 1.0f - angle * (steeringAssist().rear * 0.01f);
            state->wheels[0].brakeLevel *= front;
            state->wheels[1].brakeLevel *= front;
            state->wheels[2].brakeLevel *= rear;
            state->wheels[3].brakeLevel *= rear;
        }
    }
    // The last three resistanceY entries hold peakNegX, peakPosX and peakPosY.
    float torque[4];
    for (int i = 0; i < 4; ++i) {
        torque[i] = params->tireSurface(i, wheelSurface(&state->wheels[i]))->resistanceY[13];
    }
    applyWheelAssists(state, params, assist, torque, enabled);
    for (int j = 0; j < 4; ++j) {
        WheelState *wheel = &state->wheels[j];
        float level = wheel->brakeLevel;
        float brake = wheel->brakeForce * params->downforceRatio[j >> 1];
        float gain = params->downforceScale[j >> 1];
        if (level != 0.0f) {
            gain *= wheel->gripLoadScale;
            float scale = brake * (1.0f - (wheel->slipInput - torque[j]) * gain);
            if (scale < 0.0f) scale = 0.0f;
            else if (scale > 1.0f) scale = 1.0f;
            scale *= level;
            if (scale == 0.0f) scale = 0.001f;
            wheel->brakeLevel = scale;
        }
    }
}
