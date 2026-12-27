#include "core/race/car_physics.h"
#include "core/graphics/scene_light.h"
#include "core/race/r5900_math.h"
#include "core/race/dynamics_conductor.h"
#include <string.h>
#include "core/race/wheel_contacts.h"

int hasCount30(const unsigned short *p);
int tractionEnabled(unsigned int params);

extern "C" {
void prepareTireForces(CarPhysics *car, DriveForceParams *assist);
void applyTireForces(CarPhysics *car, DriveForceParams *assist, int enabled);
}

extern "C" void measureSteeringBalance(CarPhysics *car) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    state->understeerAmount = 0.0f;
    state->oversteerAmount = 0.0f;
    if (state->vx <= 0.0f) return;
    float grip = 0.0f;
    for (int i = 0; i < 4; ++i) {
        grip += params->tireSurface(i, wheelSurface(&state->wheels[i]))->loadGrip;
    }
    float steer = state->steerAngle;
    float yaw = state->yawRate;
    float yawAcceleration = state->yawAcceleration;
    if (steer * yaw >= 0.0f) {
        if (steer < 0.0f) {
            steer = -steer;
            yaw = -yaw;
            yawAcceleration = -yawAcceleration;
        }
        float expected = state->vx * raceCosine(steer) / params->wheelbase;
        if (expected > 0.0f) {
            float side = state->f_4c8;
            if (side < 0.0f) side = -side;
            side /= grip;
            if (side > 0.2f) {
                if (yawAcceleration * yaw > 0.0f) yaw += yawAcceleration * 0.5f;
                if (yaw < expected) state->understeerAmount = 1.0f - yaw / expected;
            }
        }
    }
    if (state->driverKind != 1 && state->driverKind != 2 && !state->pitState) {
        float slip = 0.0f;
        for (int i = 2; i < 4; ++i) {
            float angle = state->orientation[i].slipAngle;
            if (angle < 0.0f) angle = -angle;
            if (angle > slip) slip = angle;
        }
        float speed = eeSqrtf(state->vx * state->vx + state->vy * state->vy) * 0.018f;
        if (speed > 1.0f) speed = 1.0f;
        float low = steeringAssist().slipLow * 0.017453292f;
        float high = steeringAssist().slipHigh * 0.017453292f;
        float limit = speed * (high - low) + low;
        if (slip >= limit) {
            float gainLow = steeringAssist().gainLow * 0.1f;
            float gainHigh = steeringAssist().gainHigh * 0.1f;
            float gain = speed * (gainHigh - gainLow) + gainLow;
            slip = gain * (slip - limit) / (1.5707964f - limit);
            if (slip > 1.0f) slip = 1.0f;
            state->oversteerAmount = slip;
        }
    } else {
        float speed = eeSqrtf(state->vx * state->vx + state->vy * state->vy);
        if (skipLowSpeedSteeringBalance && speed < 25.0f / 3.6f) return;
        float centripetal = speed * state->yawRate;
        float side = state->f_4c8;
        if (centripetal * side >= 0.0f) return;
        if (centripetal < 0.0f) centripetal = -centripetal;
        if (side < 0.0f) side = -side;
        centripetal -= side;
        if (centripetal < 0.0f) centripetal = 0.0f;
        state->oversteerAmount = 2.0f * centripetal / grip;
    }
}

extern "C" {

void updateDriveForces(CarPhysics *car) {
    DriveForceParams *forces = &car->params.driveForces;
    CarStateSub *state = &car->state;
    prepareTireForces(car, forces);
    applyTireForces(car, forces, state->handBrakeInput < 0.1f);
}

void updateTireForces(CarPhysics *car) {
    DriveForceParams *forces = &car->control.tuning.drive;
    prepareTireForces(car, forces);
    applyTireForces(car, forces, 1);
}

}

extern "C" void updateCarForces(CarPhysics *car) {
    CarStateSub *state = &car->state;
    measureSteeringBalance(car);
    state->tcsAssistState = 0;
    state->asmAssistState = 0;
    switch (state->driverKind) {
    case 0:
        if (state->pitState == 0 || state->pitTimer != 0) {
            updateDriveForces(car);
        } else {
            updateTireForces(car);
            state->tcsAssistState = tractionEnabled((unsigned int)&car->params.driveForces);
            state->asmAssistState = hasCount30((const unsigned short *)&car->params.driveForces);
        }
        break;
    case 1:
        updateTireForces(car);
        break;
    case 2:
        updateTireForces(car);
        break;
    }
}
