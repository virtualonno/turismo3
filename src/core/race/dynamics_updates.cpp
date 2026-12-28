#include "core/race/dynamics_conductor.h"
#include "core/race/driving_input.h"
#include "core/graphics/scene_light.h"
#include "core/race/control_tuning.h"
#include "core/race/steer_curve.h"
#include <string.h>
#include <new>
#include "core/system/unit_arena_64.h"

SteerCurve raceSteerCurve0 __attribute__((section(".bss"))) = { 0 };
SteerCurve raceSteerCurve1 __attribute__((section(".bss"))) = { 0 };
float raceSteerTurnSpeedBySurface[3] __attribute__((section(".bss"))) = { 0 };
float raceSteerReturnSpeedBySurface[3] __attribute__((section(".bss"))) = { 0 };
float raceAnalogSteerSpeedBySurface[3] __attribute__((section(".bss"))) = { 0 };
float raceSteerSpringGain __attribute__((section(".sdata"))) = 100.0f;
float raceSteerDampingGain __attribute__((section(".sdata"))) = 5.0f;
float raceSteerReturnGain __attribute__((section(".sdata"))) = 50.0f;
float raceSteerBoundSlewRate __attribute__((section(".sdata"))) = 1.5707964f;
float raceWheelFloorTarmacAssist __attribute__((section(".sdata"))) = 0.13962634f;
float raceWheelFloorDirtAssist __attribute__((section(".sdata"))) = 0.2617994f;
float raceWheelFloorTarmacWideAssist __attribute__((section(".sdata"))) = 0.20943952f;
float raceWheelFloorDirtWideAssist __attribute__((section(".sdata"))) = 0.34906584f;
float raceRampDeadzone __attribute__((section(".sdata"))) = 0.1f;
float raceRampRates[6] = {1.0f / 6.0f, 1.0f / 6.0f, 1.0f / 6.0f, 1.0f / 6.0f, 1.0f, 1.0f};
unsigned char raceSurfaceSteerClass[16] = {
    0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 2, 2, 2, 2
};

struct DriverLine;
void sampleGhostInput(GhostEntry *entry, GhostInput *input);
void updateAutomaticDriver(CarPhysics *car, GhostInput *input);
extern "C" {
void initRaceControlTables();
void updateDriverLine(DriverLine *line);
void applyDriverLine(DriverLine *driver);
struct SteerInputPacket {
    unsigned char flags;
    unsigned char modeAndShift[3];
    short steer;
    short reserved;
    short button;
};

void initRaceContext(int) {
    RaceControlConfig *cfg = &raceControlConfig;
    raceRampRates[0] = 100.0f / ((float)cfg->rampFrames[0] * (float)raceFramesPerSecond);
    raceRampRates[1] = 100.0f / ((float)cfg->rampFrames[1] * (float)raceFramesPerSecond);
    raceRampRates[2] = 100.0f / ((float)cfg->rampFrames[2] * (float)raceFramesPerSecond);
    raceRampRates[3] = 100.0f / ((float)cfg->rampFrames[3] * (float)raceFramesPerSecond);
    raceRampRates[4] = 100.0f / ((float)cfg->rampFrames[4] * (float)raceFramesPerSecond);
    raceRampRates[5] = 100.0f / ((float)cfg->rampFrames[5] * (float)raceFramesPerSecond);
    if (raceRampRates[0] > 1.0f) raceRampRates[0] = 1.0f;
    if (raceRampRates[1] > 1.0f) raceRampRates[1] = 1.0f;
    if (raceRampRates[2] > 1.0f) raceRampRates[2] = 1.0f;
    if (raceRampRates[3] > 1.0f) raceRampRates[3] = 1.0f;
    if (raceRampRates[4] > 1.0f) raceRampRates[4] = 1.0f;
    if (raceRampRates[5] > 1.0f) raceRampRates[5] = 1.0f;
    raceRampDeadzone = (float)cfg->rampDeadzoneRaw * 0.01f;
    raceSteerSpringGain = (float)cfg->threshold0Raw;
    raceSteerDampingGain = (float)cfg->threshold1Raw * 0.1f;
    raceSteerReturnGain = (float)cfg->threshold2Raw;
    raceSteerTurnSpeedBySurface[0] = (float)(cfg->rangeMinRaw[0] * 10) * 0.017453292f;
    raceSteerTurnSpeedBySurface[1] = (float)(cfg->rangeMidRaw * 10) * 0.017453292f;
    raceSteerTurnSpeedBySurface[2] = raceSteerTurnSpeedBySurface[0];
    raceSteerReturnSpeedBySurface[0] = (float)(cfg->rangeMinRaw[1] * 10) * 0.017453292f;
    raceSteerReturnSpeedBySurface[1] = (float)(cfg->rangeMidRaw * 10) * 0.017453292f;
    raceSteerReturnSpeedBySurface[2] = raceSteerReturnSpeedBySurface[0];
    raceAnalogSteerSpeedBySurface[0] = (float)(cfg->rangeMaxRaw * 10) * 0.017453292f;
    raceAnalogSteerSpeedBySurface[1] = raceAnalogSteerSpeedBySurface[0];
    raceAnalogSteerSpeedBySurface[2] = raceAnalogSteerSpeedBySurface[0];
    raceSteerBoundSlewRate = (float)(cfg->steerLimitRaw[0] * 10) * 0.017453292f;
    raceWheelFloorTarmacAssist = (float)cfg->steerLimitRaw[1] * 0.017453292f;
    raceWheelFloorDirtAssist = (float)cfg->steerLimitRaw[2] * 0.017453292f;

    initSteerCurve(&raceSteerCurve0, cfg->steerCurve0Mode, cfg->steerCurve0Param);
    initSteerCurve(&raceSteerCurve1, cfg->steerCurve1Mode, cfg->steerCurve1Param);
    initRaceControlTables();
}

void updateLaunchControl(CarPhysics *car, const signed char *input, unsigned char *flags, int mode) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    if (state->stationaryHold != 0 || state->pitTimer != 0 || state->pitState == 8) {
        state->clutchEngagement = 0.0f;
        return;
    }
    if (mode == 3) {
        float brake = state->f_42c;
        state->f_42c = 0.0f;
        state->clutchEngagement = 1.0f - brake;
        if (state->clutchEngagement != state->f_42c) {
            flags[1] = 0;
            flags[0] = 0;
        }
        return;
    }
    const ControllerSample *sample = reinterpret_cast<const ControllerSample *>(input);
    if (mode == 6 && (sample->shift != 0 || sample->pedals[2] != 0)) {
        state->clutchEngagement = 0.0f;
        return;
    }
    if (params->transmission.drivenAxle == 1 && state->handBrakeInput > 0.8f) {
        state->clutchEngagement = 0.0f;
        return;
    }
    if (state->clutchState == 0) {
        state->clutchEngagement = 0.0f;
        if (state->f_42c < 0.25f) {
            state->clutchEngagement = 1.0f;
        }
        return;
    } else {
        state->clutchEngagement = 1.0f;
        if (state->engineRpm < params->engine.idleRpm) {
            state->clutchEngagement = 0.0f;
        }
    }
}

void updateSteerInput(CarStateSub *state, const SteerInputPacket *input) {
    if ((input->flags & 1) == 0) {
        if (input->steer == 0) {
            state->f_523 = 0;
        } else if (input->steer > 0) {
            state->f_523 = 100;
        } else {
            state->f_523 = -100;
        }
    } else {
        state->f_523 = (input->steer * 100) / 4096;
    }

    if ((input->flags & 2) == 0) {
        if (input->button == 0) {
            state->fullThrottleHold = 0;
        }
    } else if (input->button != 4096) {
        state->fullThrottleHold = 0;
    }
}

void approachControl(float *value, float target, float step) {
    float x = *value;
    if (x < target) {
        x += step;
        if (x > target) x = target;
    } else if (x > target) {
        x -= step;
        if (x < target) x = target;
    }
    *value = x;
}
}

void dampSteering(CarPhysics *car, float target, float limit, float returnLimit) {
    CarStateSub *state = &car->state;
    float dt = car->distanceScale;
    float speed = state->steerVelocity;
    float angle = state->steerAngle;
    float accel = (target - state->steerAngle) * raceSteerSpringGain - speed * raceSteerDampingGain;
    if ((angle > 0.0f && angle > target) || (angle < 0.0f && angle < target)) {
        accel -= state->steerAngle * raceSteerReturnGain;
        limit = returnLimit;
    }
    speed += accel * dt;
    if (speed > limit) speed = limit;
    else if (speed < -limit) speed = -limit;
    float next = angle + speed * dt;
    if ((state->steerAngle <= target && next >= target) || (state->steerAngle >= target && next <= target)) {
        state->steerAngle = target;
        state->steerVelocity = 0.0f;
    } else {
        state->steerAngle = next;
        state->steerVelocity = speed;
    }
}

struct CarDriverControlModeView {
    unsigned char header[0x136f];
    signed char controlMode;
};

void setCarDriverControlMode(unsigned int car, unsigned int mode) {
    reinterpret_cast<CarDriverControlModeView *>(car)->controlMode = mode;
}

int carDriverControlMode(unsigned int car) {
    return reinterpret_cast<const CarDriverControlModeView *>(car)->controlMode;
}

extern "C" {
// Evaluates steering limits from surface and slip curves and maps raw 12-bit
// controller steering, throttle, brake, and reverse inputs onto car state.
void evaluateCarControls(CarPhysics *car, const ControllerSample *input, unsigned char *output) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    int surface = 0;
    int wheelSurface = 0;
    float speed = state->vx;
    float step = car->distanceScale;
    int left = raceSurfaceSteerClass[state->wheels[0].surface];
    int right = raceSurfaceSteerClass[state->wheels[1].surface];
    if (left == right) wheelSurface = left;
    float slip = (state->wheels[0].slipDirection + state->wheels[1].slipDirection) * 0.5f;
    switch (car->conductor->getCourseIndex()) {
    case 0:
        break;
    case 1:
        surface = 2;
        break;
    case 2:
        surface = 1;
        break;
    }
    if (speed < 0.0f) speed = 0.0f;
    float maxSteer;
    if (input->mode != 4) {
        if (surface == 1) surface = wheelSurface;
        if (surface != 1) maxSteer = params->steerCurves[0].table.evaluateLinear(speed);
        else maxSteer = params->steerCurves[2].table.evaluateLinear(speed);
    } else {
        if (surface != 1) maxSteer = params->steerCurves[1].table.evaluateLinear(speed);
        else maxSteer = params->steerCurves[2].table.evaluateLinear(speed);
    }
    int slipLimited = 1;
    if (input->mode == 4) {
        float floor;
        switch (carDriverControlMode(reinterpret_cast<unsigned int>(car))) {
        case 3:
            slipLimited = 0;
        case 1:
            floor = surface == 1 ? raceWheelFloorDirtAssist : raceWheelFloorTarmacAssist;
            if (maxSteer < floor) maxSteer = floor;
            break;
        case 2:
            floor = surface == 1 ? raceWheelFloorDirtWideAssist : raceWheelFloorTarmacWideAssist;
            if (maxSteer < floor) maxSteer = floor;
            break;
        case 4:
            slipLimited = 0;
            break;
        }
    }
    float minSteer = -maxSteer;
    if (slipLimited) {
        if (minSteer <= slip && slip <= maxSteer) {
            state->steerSlipRatio = 0.0f;
        } else if (slip > 0.0f) {
            maxSteer = slip;
            state->steerSlipRatio = maxSteer;
        } else if (slip < 0.0f) {
            minSteer = slip;
            state->steerSlipRatio = slip;
        }
    }
    if (maxSteer > params->maxSteerRad) maxSteer = params->maxSteerRad;
    if (minSteer < -params->maxSteerRad) minSteer = -params->maxSteerRad;
    state->steerForceScale = 1.0f;
    if ((input->flags & 1) == 0) {
        output[3] = 1;
        state->maxSteerAngle = maxSteer;
        state->minSteerAngle = minSteer;
        float target;
        if (input->steering > 0) target = maxSteer;
        else if (input->steering < 0) target = minSteer;
        else target = 0.0f;
        dampSteering(car, target, raceSteerTurnSpeedBySurface[surface], raceSteerReturnSpeedBySurface[surface]);
    } else if (input->mode == 4) {
        output[3] = 0;
        int steering = input->steering;
        float amount = steering * (1.0f / 4096.0f);
        unsigned short previous = car->steerInputCurrent;
        car->steerInputCurrent = steering;
        car->steerInputPrevious = previous;
        float angle;
        switch (carDriverControlMode(reinterpret_cast<unsigned int>(car))) {
        case 0:
        case 1:
        case 2:
        case 3:
            approachControl(&state->maxSteerAngle, maxSteer, raceSteerBoundSlewRate * step);
            approachControl(&state->minSteerAngle, minSteer, raceSteerBoundSlewRate * step);
            if (amount >= 0.0f) angle = state->maxSteerAngle * amount;
            else angle = -state->minSteerAngle * amount;
            break;
        case 4:
            angle = params->maxSteerRad * amount;
            break;
        default:
            angle = 0.0f;
            break;
        }
        state->steerAngle = angle;
    } else if (input->mode == 2 || input->mode == 3) {
        state->maxSteerAngle = maxSteer;
        state->minSteerAngle = minSteer;
        int steering = input->steering;
        float amount = steering * (1.0f / 4096.0f);
        float target;
        if (amount >= 0.0f) target = maxSteer * amount;
        else target = -minSteer * amount;
        if (steering != 0) {
            if (input->mode == 3) output[3] = 1;
            else output[3] = 2;
        }
        if (output[3] == 1) dampSteering(car, target, raceSteerTurnSpeedBySurface[surface], raceSteerReturnSpeedBySurface[surface]);
        else dampSteering(car, target, raceAnalogSteerSpeedBySurface[surface], raceAnalogSteerSpeedBySurface[surface]);
    }
    if (state->steerSlipRatio != 0.0f) {
        state->steerSlipRatio = state->steerAngle / state->steerSlipRatio;
        if (state->steerSlipRatio < 0.0f) state->steerSlipRatio = 0.0f;
        else if (state->steerSlipRatio > 1.0f) state->steerSlipRatio = 1.0f;
    }

    int mode = 0;
    if (state->driverKind != 1 && state->pitState == 0) mode = state->transmissionMode;
    int analog = 1;
    unsigned short throttle = input->pedals[0];
    if ((input->flags & 2) == 0) {
        throttle <<= 12;
        analog = 0;
    }
    unsigned short reverse = input->pedals[2];
    int reverseAnalog = 1;
    if ((input->flags & 8) == 0) {
        reverse <<= 12;
        reverseAnalog = 0;
    }
    if (state->pitTimer) reverse = 0;
    switch (mode) {
    case 0:
    case 1:
    case 2:
        if (reverse < throttle) {
            reverse = 0;
        } else {
            analog = reverseAnalog;
            throttle = reverse;
        }
        break;
    case 5:
        reverse = 0;
        break;
    case 3:
    case 4:
    case 6:
        break;
    }
    output[0] = reverse != 0;
    float value = 0.0f;
    int ramp;
    if (!analog) {
        value = state->f_428;
        if (throttle) {
            value += raceRampRates[0];
            if (value > 1.0f) value = 1.0f;
            if (reverse == 0) {
                output[2] = 1;
                ramp = 1;
            } else {
                output[2] = 2;
                ramp = 2;
            }
        } else {
            value -= raceRampRates[1];
            if (value < 0.0f) {
                output[2] = 0;
                value = 0.0f;
            }
            ramp = output[2];
            if (ramp == 2) output[0] = 1;
        }
    } else if (throttle) {
        value = throttle * (1.0f / 4096.0f);
        value += raceRampDeadzone * (1.0f - value);
        output[2] = 0;
        ramp = 0;
    } else {
        ramp = output[2];
        if (ramp) {
            value = state->f_428 - raceRampRates[1];
            if (value <= 0.0f) {
                output[2] = 0;
                value = 0.0f;
                ramp = 0;
            }
            if (ramp == 2) output[0] = 1;
        }
    }
    if (!ramp && input->mode == 4) value = evalSteerCurve(&raceSteerCurve0, value, 0);
    state->f_428 = value;

    if ((input->flags & 4) == 0) {
        if (input->pedals[1]) {
            state->f_42c += raceRampRates[2];
            if (state->f_42c > 1.0f) state->f_42c = 1.0f;
        } else {
            state->f_42c -= raceRampRates[3];
            if (state->f_42c < 0.0f) state->f_42c = 0.0f;
        }
    } else {
        float brake = input->pedals[1] * (1.0f / 4096.0f);
        if (brake != 0.0f) brake += raceRampDeadzone * (1.0f - brake);
        if (input->mode == 4) brake = evalSteerCurve(&raceSteerCurve1, brake, 0);
        state->f_42c = brake;
    }
    if (state->pitTimer == 0) output[1] = input->shift;
    else output[1] = 0;

    if ((input->flags & 16) == 0) {
        if (input->pedals[3]) {
            state->handBrakeInput += raceRampRates[4];
            if (state->handBrakeInput > 1.0f) state->handBrakeInput = 1.0f;
        } else {
            state->handBrakeInput -= raceRampRates[5];
            if (state->handBrakeInput < 0.0f) state->handBrakeInput = 0.0f;
        }
    } else {
        float handbrake = input->pedals[3] * (1.0f / 4096.0f);
        if (handbrake != 0.0f) handbrake += raceRampDeadzone * (1.0f - handbrake);
        state->handBrakeInput = handbrake;
    }
    updateLaunchControl(car, reinterpret_cast<const signed char *>(input), output, mode);
}

void updateCarControls(CarPhysics *car, void *input) {
    evaluateCarControls(car, reinterpret_cast<const ControllerSample *>(input),
                        reinterpret_cast<unsigned char *>(car) + 4868);
    CarStateSub *state = &car->state;
    state->appliedThrottle = state->f_428;
    car->setWheelLevels(state->f_42c);
}
void updateDriverControls(DriverLine *);
void updatePitControls(CarPhysics *car) {
    updateDriverControls((DriverLine *)&car->control);
    CarStateSub *state = &car->state;
    if (state->pitState == 8) state->handBrakeInput = 1.0f;
}
}

void dispatchDrivingInput(CarPhysics *car) {
    CarStateSub *state = &car->state;
    GhostInput input;
    sampleGhostInput((GhostEntry *)car->drivingRecord, &input);
    if (!state->isAiEntry)
        car->conductor->updateGhost((GhostEntry *)car->drivingRecord, &input);
    state->fullThrottleHold = 1;
    switch (state->driverKind) {
    case 0:
        updateSteerInput(state, (SteerInputPacket *)&input);
        if (!state->pitState || state->pitTimer) {
            updateCarControls(car, &input);
            updateDriverLine((DriverLine *)&car->control);
        } else {
            updateAutomaticDriver(car, &input);
            applyDriverLine((DriverLine *)&car->control);
            updatePitControls(car);
        }
        break;
    case 1:
        updateSteerInput(state, (SteerInputPacket *)&input);
        updateAutomaticDriver(car, &input);
        updatePitControls(car);
        break;
    case 2:
        updateAutomaticDriver(car, &input);
        updatePitControls(car);
        break;
    }
}
