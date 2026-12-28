#include "core/race/car_physics.h"

float updateTurboThrottle(CarPhysics *car, float throttle);

void resetWheelForces(CarPhysics *car) {
    for (int i = 0; i < 4; ++i) {
        TireForces *force = &car->state.orientation[i];
        force->total = -car->params.transmission.tireRadius[i >> 1] * (force->longitudinal + force->lateral);
        if (car->state.wheels[i].rollingSpeed != 0.0f) {
            if (car->state.wheels[i].rollingSpeed > 0.0f) force->total -= force->resistance;
            else force->total += force->resistance;
        }
    }
}

void scaleWheelForces(CarPhysics *car) {
    CarStateSub *state = &car->state;
    TransmissionParams *trans = &car->params.transmission;
    for (int i = 0; i < 2; ++i) {
        switch (trans->diffType[i]) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
            continue;
        case 6:
        case 7:
            break;
        default:
            continue;
        }
        if (state->vx < 10.0f * (1.0f / 3.6f)) continue;
        if (state->vx > 180.0f * (1.0f / 3.6f)) continue;
        float amount = state->steerAngle;
        if (amount < 0.0f) amount = -amount;
        amount *= 3.8197186f;
        if (amount > 1.0f) amount = 1.0f;
        float transfer = amount * trans->diffInitial[i];
        if (transfer == 0.0f) continue;
        TireForces *left = &state->orientation[i * 2];
        TireForces *right = &state->orientation[i * 2 + 1];
        WheelState *rightWheel = &state->wheels[i * 2 + 1];
        WheelState *leftWheel = &state->wheels[i * 2];
        float target = (leftWheel->rollingSpeed + rightWheel->rollingSpeed) * 0.5f;
        float offset = target * 0.125f;
        if (state->steerAngle > 0.0f) target += offset;
        else if (state->steerAngle < 0.0f) target -= offset;
        float gain = transfer * 0.4375f;
        float loss = transfer * 0.5625f;
        if (rightWheel->rollingSpeed < target) {
            right->total += gain;
            left->total -= loss;
        } else if (rightWheel->rollingSpeed > target) {
            right->total -= loss;
            left->total += gain;
        }
    }
}

float centerLockFactor(CarPhysics *car, float torque, float, float rear) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    float accel = state->lateralGripLoad;
    if (accel < 0.0f) accel = -accel;
    float scale;
    if (accel <= 0.25f) scale = 1.0f;
    else if (accel >= 1.0f) scale = 0.25f;
    else scale = 1.0f - (accel - 0.25f) * 0.75f / 0.75f;
    float lock = params->transmission.lockingTorque;
    if (lock != 0.0f) {
        if ((state->f_436 == 0 && state->clutchState == 1) || !state->clutchState) return 98000.0f;
        if (scale == 1.0f) {
            if (state->clutchState == 2 || state->f_42c > 0.75f) return 98000.0f;
            if (torque > 0.0f && torque + rear > 0.0f) return 98000.0f;
            if (torque < 0.0f && torque + rear < 0.0f) return 98000.0f;
        }
    }
    float frontSpeed = state->axleSpeed[0];
    float diff = state->axleSpeed[1] - frontSpeed;
    if (diff < 0.0f) diff = -diff;
    diff *= params->transmission.split;
    diff *= scale;
    if (diff >= 1.0f) {
        diff = 1.0f;
        if (lock != 0.0f) diff = 98000.0f;
    }
    return diff;
}

float engineSpeedFactor(float speed) {
    if (speed < 0.0f) speed = -speed;
    speed -= 52.35988f;
    if (speed < 0.0f) speed = 0.0f;
    speed = speed / 837.75806f + 1.0f;
    if (speed >= 1.125f) speed = 1.125f;
    return speed;
}

/* Splits the engine torque between the axles and advances both axle speeds. */
void distributeDriveTorque(CarPhysics *car) {
    enum { axlesFree, axlesCoupled, axlesDifferential, axlesLocked };
    const float rigidLock = 98000.0f;
    CarStateSub *state = &car->state;
    TransmissionParams *trans = &car->params.transmission;
    float dt = car->distanceScale;
    float torque = 0.0f;
    float sum[2];
    float inertia[2];

    if (state->clutchState) {
        switch (trans->centerDiffType) {
        case 0:
        case 4:
        case 5:
        case 6:
            state->wheels[2].locked |= 8;
            state->wheels[3].locked |= 8;
            break;
        case 1:
            state->wheels[0].locked |= 8;
            state->wheels[1].locked |= 8;
            break;
        case 2:
            state->wheels[0].locked |= 8;
            state->wheels[1].locked |= 8;
            state->wheels[2].locked |= 4;
            state->wheels[3].locked |= 4;
            break;
        case 3:
        case 7:
            state->wheels[0].locked |= 4;
            state->wheels[1].locked |= 4;
            state->wheels[2].locked |= 8;
            state->wheels[3].locked |= 8;
            break;
        }
    }
    if (state->clutchState) {
        float engine = updateTurboThrottle(car, state->appliedThrottle);
        if (state->clutchState == 1) {
            torque = engine;
        } else {
            if (state->clutchState == 3) {
                torque = trans->weightForce;
            } else {
                torque = state->driveTorque * 0.05f;
                if (engine > 0.0f) torque += engineSpeedFactor(state->shiftStartEngineSpeed - state->shiftTargetEngineSpeed) * engine;
            }
            if (state->shiftStartEngineSpeed < state->shiftTargetEngineSpeed) torque = -torque;
            state->engineSpeed += (engine - torque) * trans->invFlywheelInertia * dt;
        }
    }
    state->absDriveTorque = torque >= 0.0f ? torque : -torque;

    torque *= trans->gearRatios[state->f_436];
    sum[0] = state->orientation[0].total + state->orientation[1].total;
    sum[1] = state->orientation[2].total + state->orientation[3].total;

    float force = 0.0f;
    int coupling = axlesFree;
    switch (trans->centerDiffType) {
    case 0:
    case 1:
        break;
    case 2:
        coupling = axlesCoupled;
        break;
    case 3:
        coupling = axlesDifferential;
        break;
    case 4:
    case 5:
    case 6:
    case 7: {
        float limit = 0.0f;
        force = 0.0f;
        switch (trans->centerDiffType) {
        case 7:
            limit = trans->split * torque;
            break;
        case 4:
            if (trans->split == 1.0f) limit = rigidLock;
            else if (state->handBrakeInput > 0.2f) break;
            else if (torque <= 0.0f) limit = rigidLock;
            else if (state->f_436 == 0 && state->clutchState == 1) limit = rigidLock;
            else limit = trans->split * torque;
            break;
        case 5:
            limit = centerLockFactor(car, torque, sum[0], sum[1]);
            if (limit != rigidLock) limit = limit * torque * 0.5f;
            break;
        case 6:
            if (!(state->handBrakeInput > 0.2f)) {
                bool reverseEngaged = state->f_436 == 0 && state->clutchState == 1;
                limit = rigidLock;
                if (!reverseEngaged) {
                    float share = state->steerAngle;
                    if (share < 0.0f) share = -share;
                    share = 1.0f - share * trans->split;
                    if (share < 0.0f) share = 0.0f;
                    if (share < 0.99f) limit = share;
                }
            }
            if (limit != rigidLock) limit = limit * torque * 0.5f;
            break;
        }
        if (state->centerDiffFlag) {
            if (limit == rigidLock) {
                coupling = axlesLocked;
            } else {
                float slip = sum[0] - sum[1] - torque;
                if (slip < 0.0f) slip = -slip;
                if (slip > trans->lockingTorque) state->centerDiffFlag = 0;
                else coupling = axlesLocked;
            }
        }
        if (!state->centerDiffFlag) {
            if (limit != rigidLock) {
                force = limit;
            } else {
                float difference = state->axleSpeed[1] - state->axleSpeed[0];
                float lock = trans->lockingTorque;
                if (difference < 0.0f) lock = -lock;
                force = lock;
            }
            if (force != 0.0f) coupling = axlesCoupled;
        }
        if (coupling) {
            state->wheels[0].locked |= 4;
            state->wheels[1].locked |= 4;
        }
        break;
    }
    }

    float extra = 0.0f;
    if (state->clutchState == 1) {
        extra = trans->flywheelInertia * trans->gearRatios[state->f_436];
        if (state->f_436 == 0) extra = -extra;
    }

    if (coupling == axlesLocked) {
        float accel = (torque + sum[0] + sum[1]) / (trans->wheelMass[0] + trans->wheelMass[1] + extra) * dt;
        float previous = state->axleSpeed[0];
        state->axleSpeed[0] = previous + accel;
        if (state->orientation[0].resistance + state->orientation[1].resistance +
                state->orientation[2].resistance + state->orientation[3].resistance != 0.0f) {
            /* Braking must neither reverse the axles nor start them from rest. */
            if (state->axleSpeed[0] * previous < 0.0f) state->axleSpeed[0] = 0.0f;
            else if (previous == 0.0f) state->axleSpeed[0] = 0.0f;
        }
        state->axleSpeed[1] = state->axleSpeed[0];
        state->axleTorque[1] = state->axleTorque[0] = torque * 0.5f;
    } else if (coupling == axlesDifferential) {
        float mean = (state->axleSpeed[0] + state->axleSpeed[1]) * 0.5f;
        float accel = (torque + sum[0] + sum[1]) / (trans->wheelMass[0] + trans->wheelMass[1] + extra) * dt;
        float previous = mean;
        mean += accel;
        if (state->orientation[0].resistance + state->orientation[1].resistance +
                state->orientation[2].resistance + state->orientation[3].resistance != 0.0f) {
            if (mean * previous < 0.0f) mean = 0.0f;
            else if (previous == 0.0f) mean = 0.0f;
        }
        float split = state->axleSpeed[0] - state->axleSpeed[1];
        float spin = (sum[0] - sum[1] - trans->split * split) * trans->invTotalWheelMass * dt;
        split *= 0.5f;
        float half = split;
        split += spin;
        if (half * split < 0.0f) split = 0.0f;
        state->axleSpeed[0] = mean + split;
        state->axleSpeed[1] = mean - split;
        state->axleTorque[1] = state->axleTorque[0] = torque * 0.5f;
    } else {
        float crossing = 0.0f;
        switch (trans->centerDiffType) {
        case 1:
            inertia[0] = trans->wheelMass[0] + extra;
            inertia[1] = 0.0f;
            state->axleTorque[0] = torque;
            state->axleTorque[1] = 0.0f;
            break;
        case 2: {
            float transfer = trans->split * (state->axleSpeed[0] - state->axleSpeed[1]);
            inertia[0] = trans->wheelMass[0] + extra;
            inertia[1] = trans->wheelMass[1];
            state->axleTorque[0] = torque - transfer;
            state->axleTorque[1] = transfer;
            break;
        }
        case 3:
            break;
        case 0:
            inertia[0] = 0.0f;
            inertia[1] = trans->wheelMass[1] + extra;
            state->axleTorque[0] = 0.0f;
            state->axleTorque[1] = torque;
            break;
        case 4:
        case 5:
        case 6:
        case 7:
            inertia[0] = trans->wheelMass[0];
            inertia[1] = trans->wheelMass[1] + extra;
            state->axleTorque[0] = force;
            state->axleTorque[1] = torque - force;
            break;
        }
        if (coupling == axlesCoupled) crossing = state->axleSpeed[0] - state->axleSpeed[1];
        for (int i = 0; i < 2; ++i) {
            if (trans->diffType[i]) {
                int left = i << 1;
                float previous = state->axleSpeed[i];
                float accel = 0.0f;
                if (inertia[i] != 0.0f) accel = (state->axleTorque[i] + sum[i]) / inertia[i] * dt;
                state->axleSpeed[i] = previous + accel;
                if (state->orientation[left].resistance + state->orientation[left + 1].resistance != 0.0f) {
                    if (state->axleSpeed[i] * previous < 0.0f) {
                        state->axleSpeed[i] = 0.0f;
                        accel = 0.0f;
                    } else if (previous == 0.0f) {
                        state->axleSpeed[i] = 0.0f;
                        accel = 0.0f;
                    }
                }
            }
        }
        if (coupling == axlesCoupled) {
            /* A clutch that pulls the axle speeds past each other has locked. */
            float split = state->axleSpeed[0] - state->axleSpeed[1];
            if ((crossing > 0.0f && split <= 0.0f) || (crossing < 0.0f && split >= 0.0f)) {
                state->axleSpeed[1 - trans->drivenAxle] = state->axleSpeed[trans->drivenAxle];
                if (trans->centerDiffType >= 4 && trans->centerDiffType <= 6) state->centerDiffFlag = 1;
            }
        }
    }
}

void updateAxleSpeeds(CarPhysics *car) {
    CarStateSub *state = &car->state;
    TransmissionParams *trans = &car->params.transmission;
    float dt = car->distanceScale;
    for (int i = 0; i < 2; ++i) {
        int left = i * 2;
        int right = left + 1;
        TireForces *first = &state->orientation[left];
        TireForces *second = &state->orientation[left + 1];
        TireForces *pair[2];
        pair[0] = first;
        pair[1] = second;
        float slip = state->wheels[left].rollingSpeed - state->wheels[right].rollingSpeed;
        int rigid = 0;
        switch (trans->diffType[i]) {
        case 1:
            rigid = 1;
            break;
        case 3:
        case 4: {
            float limit;
            float value;
            if (state->axleTorque[i] >= 0.0f) limit = state->axleTorque[i] * trans->diffAccel[i];
            else limit = trans->diffDecel[i] * -state->axleTorque[i];
            value = trans->diffInitial[i];
            if (limit < value) limit = value;
            if (state->axleFlag[i]) {
                value = first->total - second->total;
                if (value > limit * 2.0f || value < -(limit * 2.0f)) {
                    state->axleFlag[i] = 0;
                } else {
                    rigid = 1;
                    break;
                }
            }
            if (slip > 0.0f) {
                first->total -= limit;
                second->total += limit;
            } else if (slip < 0.0f) {
                first->total += limit;
                second->total -= limit;
            }
            break;
        }
        case 5: {
            float square = slip * slip;
            if (square > trans->diffInitial[i]) square = trans->diffInitial[i];
            float limit = trans->diffAccel[i] * square;
            if (slip > 0.0f) {
                first->total -= limit;
                second->total += limit;
            } else if (slip < 0.0f) {
                first->total += limit;
                second->total -= limit;
            }
            break;
        }
        case 0:
        case 2:
        case 6:
        case 7:
            break;
        }
        int type = trans->diffType[i];
        if (rigid) type = 1;
        switch (type) {
        case 0:
            for (int k = 0; k < 2; ++k) {
                WheelState *wheel = &state->wheels[left + k];
                float old = wheel->rollingSpeed;
                float speed = old + pair[k]->total * trans->wheelInertia[i] * dt;
                if (pair[k]->resistance != 0.0f) {
                    if (old > 0.0f) {
                        if (speed < 0.0f) speed = 0.0f;
                    } else if (old < 0.0f) {
                        if (speed > 0.0f) speed = 0.0f;
                    } else {
                        speed = 0.0f;
                    }
                }
                wheel->rollingSpeed = speed;
            }
            break;
        case 1: {
            float speed = trans->tireRadius[i] * state->axleSpeed[i];
            state->wheels[left].rollingSpeed = state->wheels[right].rollingSpeed = speed;
            break;
        }
        default: {
            float half = slip * 0.5f;
            half += (pair[0]->total - pair[1]->total) * trans->wheelInertia[i] * 0.5f * dt;
            if (slip * half < 0.0f) {
                half = 0.0f;
                if (type == 3 || type == 4) state->axleFlag[i] = 1;
            }
            float speed = trans->tireRadius[i] * state->axleSpeed[i];
            state->wheels[left].rollingSpeed = speed + half;
            state->wheels[right].rollingSpeed = speed - half;
            break;
        }
        }
    }
}
