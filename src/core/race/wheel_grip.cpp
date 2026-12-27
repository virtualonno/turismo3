#include "core/graphics/ee_math.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/car_physics.h"

float sceneAtan2(float y, float x);
void updateCarDrivetrain(CarPhysics *car);

extern "C" {
int hasRaceValue(CarPhysics *car);
void updateCarStep(CarPhysics *car);
}

int applyWearGrip(CarStateSub *state, CarParamsSub *params, FreshTireState *fresh) {
    int active = fresh->maxWear != 0.0f;
    if (!active) return 0;
    if (state->pitFlags & 0x10) return 0;
    for (int i = 0; i < 4; ++i) {
        WheelState *wheel = &state->wheels[i];
        float wear = wheel->tireWear;
        if (wear >= fresh->maxWear) {
            wheel->tireWear = fresh->maxWear;
            wheel->wearGripFactor = 1.0f - fresh->maxLoss;
            wheel->tireHeatLevel = 127;
        } else if (wear >= fresh->wornWear) {
            float t = (wear - fresh->wornWear) / (fresh->maxWear - fresh->wornWear);
            wheel->wearGripFactor = 1.0 - fresh->wornLoss - t * (fresh->maxLoss - fresh->wornLoss);
            if (t >= 1.0f) wheel->tireHeatLevel = 127;
            else wheel->tireHeatLevel = (int)(t * 63.9f) + 64;
        } else if (wear >= fresh->warmWear) {
            float t = (wear - fresh->warmWear) / (fresh->wornWear - fresh->warmWear);
            wheel->wearGripFactor = 1.0 - fresh->warmLoss - t * (fresh->wornLoss - fresh->warmLoss);
            if (t >= 1.0f) wheel->tireHeatLevel = 64;
            else wheel->tireHeatLevel = (int)(t * 31.9f) + 32;
        } else if (wear >= 0.0f) {
            float t = wear / fresh->warmWear;
            wheel->wearGripFactor = 1.0f - fresh->warmLoss * t;
            if (t >= 1.0f) wheel->tireHeatLevel = 32;
            else wheel->tireHeatLevel = (int)(t * 31.9f);
        } else if (wear >= fresh->wear) {
            float t = -wear / -fresh->wear;
            wheel->wearGripFactor = 1.0f - fresh->loss * t;
            if (t >= 1.0f) wheel->tireHeatLevel = -63;
            else wheel->tireHeatLevel = -(int)(t * 63.9f);
        } else {
            wheel->tireHeatLevel = -128;
            wheel->wearGripFactor = 1.0f;
        }
        TireSurfaceParams *tire = params->tireSurface(i, wheel->surface);
        if (wheel->wearGripFactor < tire->surfaceGrip[11]) wheel->wearGripFactor = tire->surfaceGrip[11];
    }
    return 1;
}

float wheelAngularSpeedForVelocity(unsigned int car, unsigned int wheel, float speed) {
    return speed / ((CarPhysics *)car)->params.transmission.tireRadius[(int)wheel >> 1];
}

void updateWheelGrip(CarPhysics *car) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    int useWear = applyWearGrip(state, params, &car->conductor->freshTire);
    float roll[2];
    roll[1] = state->angles[rollAxis] - state->groundAngles[rollAxis];
    roll[0] = -roll[1];
    for (int i = 0; i < 4; ++i) {
        WheelState *wheel = &state->wheels[i];
        TireSurfaceParams *surface = params->tireSurface(i, wheel->surface);
        float grip = wheel->load;
        float load = wheelAngularSpeedForVelocity((unsigned)params, i, grip);
        grip *= surface->lastCurve.evaluateLinear(load);
        if (useWear) grip *= wheel->wearGripFactor;
        int axle = i >> 1;
        grip *= params->rideHeight[axle];
        float angle = roll[i & 1] + params->camber[axle];
        float scale = params->aeroTables[axle].evaluateLinear(angle);
        wheel->brakeForce = grip * surface->surfaceGrip[wheel->surface] * scale;
    }
}

float wheelSlipDirection(float *outFactor, float x, float y) {
    float speed = EeMath::sqrt(y * y + x * x);
    if (speed >= 10.0f / 3.6f) {
        speed = 1.0f;
    } else if (speed <= 1.0f / 3.6f) {
        speed = 0.0f;
    } else {
        speed = (speed - 1.0f / 3.6f) * 0.4f;
    }
    *outFactor = speed;
    if (speed == 0.0f) {
        return 0.0f;
    }
    return sceneAtan2(-y, x);
}

void updateWheelSlipDirections(CarPhysics *car) {
    for (int i = 0; i < 4; ++i) {
        WheelState *wheel = car->state.wheels + i;
        wheel->slipDirection = wheelSlipDirection(&wheel->slipFactor,
                                                  wheel->longitudinalSpeed, wheel->lateralSpeed);
    }
}

void updateCarFrame(CarPhysics *car) {
    CarStateSub *state = &car->state;
    state->stationaryHold = (hasRaceValue(car) != 0);
    if (state->pitTimer != 0) {
        --state->pitTimer;
    }
    car->tickPitMessage();
    updateCarStep(car);
    updateCarDrivetrain(car);
    typedef float (EngineParams::*DragFn)(float, EngineCondition *);
    EngineParams *engine = &car->params.engine;
    EngineCondition *cond = &state->condition;
    state->driveTorque = engine->torque(state->engineSpeed, cond);
    state->dragTorque = (engine->*(DragFn)&EngineParams::angularMomentum)(state->engineSpeed, cond);
    updateWheelGrip(car);
    updateWheelSlipDirections(car);
}
