#include "core/race/car_physics.h"

float draftRange = 0.8f;
static float draftDragScale = 0.875f;
static float draftDownforceScale = 0.875f;
static float draftRiseRate = 1.0f;
static float draftFallRate = 0.25f;

void initDraftParams() {
    draftRange = (float)defaultCarOptions.draftRangeRaw * 0.1f;
    if (defaultCarOptions.draftRangeRaw != 0) {
        draftDragScale = (float)defaultCarOptions.draftDragRaw / (float)defaultCarOptions.draftRangeRaw;
        draftDownforceScale = (float)defaultCarOptions.draftDownforceRaw / (float)defaultCarOptions.draftRangeRaw;
    } else {
        draftDragScale = 0.0f;
        draftDownforceScale = 0.0f;
    }
    if (defaultCarOptions.draftRiseRaw != 0) {
        draftRiseRate = 10.0f / (float)defaultCarOptions.draftRiseRaw;
    } else {
        draftRiseRate = 1.0f;
    }
    if (defaultCarOptions.draftFallRaw != 0) {
        draftFallRate = 10.0f / (float)defaultCarOptions.draftFallRaw;
    } else {
        draftFallRate = 0.25f;
    }
}

static inline float forwardSpeed(const CarPhysics *car) {
    const CarStateSub *state = &car->state;
    return state->vx;
}

void updateCarDrivetrain(CarPhysics *car) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    float dt = car->distanceScale;
    float speedSquared = forwardSpeed(car) * forwardSpeed(car);
    if (state->draftInput != 0.0f) {
        state->draftLevel += state->draftInput * draftRiseRate * dt;
        if (state->draftLevel > 1.0f) state->draftLevel = 1.0f;
    } else {
        state->draftLevel -= draftFallRate * dt;
        if (state->draftLevel < 0.0f) state->draftLevel = 0.0f;
    }
    float drag = params->dragCoeff * ((draftDragScale + (1.0f - draftDragScale) * (1.0f - state->draftLevel)) * speedSquared);
    if (forwardSpeed(car) >= 0.0f) drag = -drag;
    state->aeroDrag = drag;
    float lift = (draftDownforceScale + (1.0f - draftDownforceScale) * (1.0f - state->draftLevel)) * speedSquared;
    for (int i = 0; i < 2; ++i) {
        state->aeroDownforce[i] = params->downforceDrag[i] * lift;
    }
}
