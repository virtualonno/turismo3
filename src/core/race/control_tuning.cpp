#include "core/race/dynamics_conductor.h"
#include "core/race/driving_input.h"
#include "core/graphics/scene_light.h"
#include "core/race/r5900_math.h"
#include "core/race/control_tuning.h"
#include "core/race/steer_curve.h"

SteerCurve raceTableCurve __attribute__((section(".bss"))) = { 0 };
float raceFfbCamberPullGain __attribute__((section(".sdata"))) = 0.0f;
float raceFfbLateralSlipGain __attribute__((section(".sdata"))) = 1.0f;
float raceFfbSteerVelocityGain __attribute__((section(".sdata"))) = 0.0f;
float raceTableRatio0 __attribute__((section(".sdata"))) = 0.0f;
float raceTableAngle0 __attribute__((section(".sdata"))) = 0.0f;
float raceTableRatio1 __attribute__((section(".sdata"))) = 0.0f;
float raceTableAngle1 __attribute__((section(".sdata"))) = 0.0f;

extern "C" void initRaceControlTables() {
    RaceControlConfig *cfg = &raceControlConfig;
    raceFfbLateralSlipGain = (float)cfg->tableScale0Raw * 0.01f;
    raceFfbCamberPullGain = (float)cfg->tableScale1Raw * 0.1f;
    initSteerCurve(&raceTableCurve, cfg->tableCurveMode, cfg->tableCurveParam);
    raceFfbSteerVelocityGain = (float)cfg->tableScale2Raw * 0.01f * (1.0f / 4096.0f);
    raceTableAngle0 = (float)cfg->tableAngle0Raw * 0.0017453292f;
    if (cfg->tableRatio0Raw == 0) {
        raceTableRatio0 = 0.0f;
    } else {
        raceTableRatio0 = ((float)cfg->tableRatio0Raw * 0.01f) / raceTableAngle0;
    }
    raceTableAngle1 = (float)cfg->tableAngle1Raw * 0.0017453292f;
    if (cfg->tableRatio1Raw == 0) {
        raceTableRatio1 = 0.0f;
    } else {
        raceTableRatio1 = ((float)cfg->tableRatio1Raw * 0.01f) / raceTableAngle1;
    }
}

void updateCarAngles(CarPhysics *car) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    if (skipDriverForceFeedback && (state->driverKind == 1 || state->driverKind == 2 || state->pitState)) {
        car->tail.forceFeedback = 128;
        return;
    }
    // Combine front-axle lateral slip, steering velocity, steer angle, and yaw slip.
    float target = state->wheels[0].slipLateral + state->wheels[1].slipLateral;
    target /= params->axleWeight[0];
    if (raceControlConfig.scaleBySpeed) target *= state->steerForceScale;
    target *= raceFfbLateralSlipGain;
    if (target > 1.0f) target = 1.0f;
    else if (target < -1.0f) target = -1.0f;
    float force = 0.0f;
    target = evalSteerCurve(&raceTableCurve, target, 0);
    target += (car->steerInputCurrent - car->steerInputPrevious) * raceFramesPerSecond * raceFfbSteerVelocityGain;
    float steer = state->steerAngle;
    if (steer > raceTableAngle0) steer = raceTableAngle0;
    else if (steer < -raceTableAngle0) steer = -raceTableAngle0;
    target += raceTableRatio0 * steer;
    for (int i = 0; i < 2; ++i) {
        float slip = state->orientation[i].slipAngle;
        if (slip > raceTableAngle1) slip = raceTableAngle1;
        else if (slip < -raceTableAngle1) slip = -raceTableAngle1;
        target += raceTableRatio1 * slip;
    }
    // Smooth or peak-hold the steering force according to the active force-feedback filter.
    switch (raceControlConfig.forceFilter) {
    case 0:
        force = target;
        state->filteredSteerForce = force;
        break;
    case 1:
        force = (state->filteredSteerForce + target) * 0.5f;
        state->filteredSteerForce = target;
        break;
    case 2: {
        float peak = target;
        float last = state->filteredSteerForce;
        if (target >= 0.0f) {
            if (target < last) peak = last;
        } else {
            if (last < target) peak = last;
        }
        force = peak;
        state->filteredSteerForce = target;
        break;
    }
    case 3:
        if (state->filteredSteerForce >= 0.0f) {
            if (state->steerForceHoldFrames < raceFramesPerSecond) ++state->steerForceHoldFrames;
            if (state->steerForceHoldFrames >= raceFramesPerSecond / 8) {
                state->filteredSteerForce -= car->distanceScale * 8.0f;
                if (state->filteredSteerForce < 0.0f) state->filteredSteerForce = 0.0f;
            }
            if (state->filteredSteerForce < target || target < 0.0f) {
                state->filteredSteerForce = target;
                state->steerForceHoldFrames = 0;
            }
        } else {
            if (state->steerForceHoldFrames < raceFramesPerSecond) ++state->steerForceHoldFrames;
            if (state->steerForceHoldFrames >= raceFramesPerSecond / 8) {
                state->filteredSteerForce += car->distanceScale * 8.0f;
                if (state->filteredSteerForce > 0.0f) state->filteredSteerForce = 0.0f;
            }
            if (state->filteredSteerForce > target || target > 0.0f) {
                state->filteredSteerForce = target;
                state->steerForceHoldFrames = 0;
            }
        }
        force = state->filteredSteerForce;
        break;
    }
    // Add road-camber self-aligning pull from both front contact planes and spring rate.
    float pull = 0.0f;
    for (int i = 0; i < 2; ++i) {
        int j;
        float sine = raceSine(state->wheels[i].steer);
        float cosine = raceCosine(state->wheels[i].steer);
        float side[3];
        for (j = 0; j < 3; ++j) side[j] = sine * state->axes[1][j] - cosine * state->axes[0][j];
        float normal[3];
        normal[0] = car->contacts[i].plane[0];
        normal[1] = -car->contacts[i].plane[2];
        normal[2] = car->contacts[i].plane[1];
        float slope = 0.0f;
        for (j = 0; j < 3; ++j) slope += side[j] * normal[j];
        pull += slope * state->wheels[i].load;
    }
    float stiffness = params->suspension[0].springRate;
    stiffness = (stiffness + 49000.0f) / 196000.0f;
    pull *= stiffness;
    force += pull * raceFfbCamberPullGain / params->axleWeight[0];
    // Below 2 km/h, replace dynamic slip torque with a gentle centering spring.
    float speed = eeSqrtf(state->velocity[0] * state->velocity[0] + state->velocity[1] * state->velocity[1]);
    if (speed < 2.0f / 3.6f) {
        float angle = state->steerAngle;
        if (angle > 0.08726646f) angle = 0.08726646f;
        else if (angle < -0.08726646f) angle = -0.08726646f;
        force = angle * 5.729578f;
    }
    if (force > 1.0f) force = 1.0f;
    else if (force < -1.0f) force = -1.0f;
    car->tail.forceFeedback = -128 - (int)(force * 127.0f);
}

void readDrivingInput(unsigned, void *);
void updateCarInput(CarPhysics *car) {
#if !GT3_WHEEL_LOAD_PIT_INPUT_GUARD
    CarStateSub *state = &car->state;
    if (state->driverKind == 1) return;
    if (state->driverKind == 2) return;
    if (state->pitState) return;
#endif
    readDrivingInput(car->drivingRecord, &car->tail);
}
