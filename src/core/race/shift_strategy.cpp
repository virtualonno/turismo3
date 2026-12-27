#include "core/race/car_physics.h"
#include "core/race/control_tuning.h"
#include "core/system/video_mode.h"

void setCarGear(unsigned int param_0, unsigned int param_1) {
    *(unsigned char *)(unsigned char *)(param_0 + 1078) = param_1;
    return;
}

int selectDriverGear(CarPhysics *car, float speed) {
    TransmissionParams *box = &car->params.transmission;
    if (speed < 0.0f) return 0;
    int top = box->gearCount;
    for (int i = 1; i < top; ++i) {
        if (speed < (box->shiftRpm - 500) * 0.10471976f / box->ratios[i]) return i;
    }
    return top;
}

void updateShiftDemand(CarStateSub *state) {
    const int frames = VideoFrameRate;
    int demand = -1;
    if (!(state->f_428 <= 0.0f)) demand = (int)((1.0f - state->f_428) * 3.0f);
    if (state->f_42c == 1.0f) demand = 0;
    if (state->shiftDemandCooldown) --state->shiftDemandCooldown;
    if (demand == state->shiftDemandLevel || demand == -1) state->shiftDemandTimer = 0;
    else if (demand < state->shiftDemandLevel) {
        if (++state->shiftDemandTimer > frames / 5) {
            --state->shiftDemandLevel;
            state->shiftDemandCooldown = frames;
            state->shiftDemandTimer = 0;
        }
    } else if (++state->shiftDemandTimer > frames) {
        ++state->shiftDemandLevel;
        state->shiftDemandCooldown = frames;
        state->shiftDemandTimer = 0;
    }
}

int shiftAutomatic(CarPhysics *car, const signed char *input, int strategy) {
    CarParamsSub *params = &car->params;
    TransmissionParams *trans = &car->params.transmission;
    CarStateSub *state = &car->state;
    int gear = state->f_436;
    if (state->manualShiftHoldFrames) --state->manualShiftHoldFrames;
    if (strategy) updateShiftDemand(state);
    if (state->shiftDelayFrames) {
        if (!--state->shiftDelayFrames && input[1]) state->shiftDelayFrames = 1;
        return -1;
    }
    if (input[0]) return gear ? 0 : -1;
    float speed = state->vx;
    if (speed > 1.0f / 3.6f && !gear) return 1;
    if (state->appliedThrottle != 0.0f) {
        if (speed < 1.0f / 3.6f) return gear == 1 ? -1 : 1;
    } else if (speed < -1.0f / 3.6f && gear) {
        return 0;
    }
    if (gear > 0 && gear < trans->gearCount) {
        if (speed > (params->engine.revLimit + 500) * 0.10471976f / trans->ratios[gear]) return gear + 1;
    }
    switch (raceControlConfig.manualOverride) {
    case 0:
        break;
    case 1:
        if (input[1]) return -1;
        break;
    case 2:
        if (input[1] > 0 && gear < params->transmission.gearCount) {
            state->shiftDelayFrames = 1;
            state->manualShiftHoldFrames = VideoFrameRate * 4;
            return gear + 1;
        }
        if (input[1] < 0 && gear > 1) {
            state->shiftDelayFrames = 1;
            state->manualShiftHoldFrames = VideoFrameRate * 4;
            return gear - 1;
        }
        if (state->manualShiftHoldFrames) return -1;
        break;
    }
    if (state->clutchState != 1) return -1;
    if (strategy) {
        if (!gear) return -1;
        int next = selectDriverGear(car, state->vx) + state->shiftDemandLevel;
        if (next > params->transmission.gearCount) next = params->transmission.gearCount;
        return gear == next ? -1 : next;
    }
    if (!gear) return -1;
    int high, low;
    if (gear == 1) {
        if (trans->gearCount == 1) return -1;
        high = trans->shiftRpm;
        low = -20000;
    } else {
        high = gear < trans->gearCount ? trans->shiftRpm : 20000;
        low = trans->downshiftRpm[gear - 2];
        if (state->f_428 < 0.05f) low += raceControlConfig.liftDownshift * 100;
        if (state->f_42c > 0.8f) low += raceControlConfig.brakeDownshift * 100;
        if (state->f_428 > 0.25f) low -= raceControlConfig.partThrottleDrop * 100;
    }
    int front = 0, rear = 0;
    switch (trans->centerDiffType) {
    case 1: case 2:
        front = 1;
        rear = 0;
        break;
    case 0: case 4: case 5: case 6:
        front = 0;
        rear = 1;
        break;
    case 3: case 7:
        front = 1;
        rear = 1;
        break;
    }
    if (state->engineRpm < low) return state->f_436 - 1;
    if (state->engineRpm > high) {
        int next = state->f_436 + 1;
        for (int i = 0; i < 4; ++i) {
            WheelState *wheel = &state->wheels[i];
            if (!front && i < 2) continue;
            if (!rear && i >= 2) break;
            if (wheel->load == 0.0f) return -1;
            if (wheel->slipInput < params->tireSurface(i, wheel->surface)->resistanceY[12] * wheel->gripLoadScale) return -1;
        }
        return next;
    }
    return -1;
}

int shiftWithLaunch(CarPhysics *car, const signed char *input) {
    CarParamsSub *params = &car->params;
    CarStateSub *state = &car->state;
    int gear = state->f_436;
    if (input[0]) return gear ? 0 : -1;
    if (!gear && state->f_428 != 0.0f) {
        int next = selectDriverGear(car, state->vx);
        return next ? next : 1;
    }
    if (state->shiftDelayFrames) {
        if (!--state->shiftDelayFrames && input[1]) state->shiftDelayFrames = 1;
    } else if (input[1] > 0 && gear < params->transmission.gearCount) {
        state->shiftDelayFrames = 1;
        return gear + 1;
    } else if (input[1] < 0 && gear > 1) {
        state->shiftDelayFrames = 1;
        return gear - 1;
    }
    return -1;
}

int shiftWithReverse(CarPhysics *car, const signed char *input) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    int gear = state->f_436;
    if (state->shiftDelayFrames) {
        if (!--state->shiftDelayFrames && (input[1] || input[0])) state->shiftDelayFrames = 1;
    } else if (input[0]) {
        if (!gear) return -1;
        state->shiftDelayFrames = 1;
        return 0;
    } else if (input[1] > 0 && gear < params->transmission.gearCount) {
        state->shiftDelayFrames = 1;
        return gear + 1;
    } else if (input[1] < 0 && gear > 1) {
        state->shiftDelayFrames = 1;
        return gear - 1;
    }
    return -1;
}

int shiftFromInput(CarPhysics *car, const signed char *input) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    int gear = state->f_436;
    if (state->shiftDelayFrames) {
        if (!--state->shiftDelayFrames && input[1]) state->shiftDelayFrames = 1;
    } else if (input[1] > 0 && gear < params->transmission.gearCount) {
        state->shiftDelayFrames = 1;
        return gear + 1;
    } else if (input[1] < 0 && gear > 0) {
        state->shiftDelayFrames = 1;
        return gear - 1;
    }
    return -1;
}

int nextGearState(CarPhysics *car, void *data) {
    CarStateSub *state = &car->state;
    const signed char *input = (const signed char *)data;
    if (state->pitTimer) return state->f_436 == 1 ? -1 : 1;
    int mode;
    if (state->driverKind == 1 || state->pitState) mode = 0;
    else mode = state->transmissionMode;
    switch (mode) {
    case 0: return shiftAutomatic(car, input, 0);
    case 2: return shiftAutomatic(car, input, 1);
    case 1: return shiftWithLaunch(car, input);
    case 3: case 4: case 6: return shiftWithReverse(car, input);
    case 5: return shiftFromInput(car, input);
    default: return -1;
    }
}
