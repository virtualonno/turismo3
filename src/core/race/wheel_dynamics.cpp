#include "core/race/dynamics_conductor.h"
#include "core/race/car_physics.h"
#include "core/race/orientation.h"
#include "core/graphics/ee_math.h"
#include "core/graphics/scene_light.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"

struct GearSpeedTable {
    char prefix[580];
    float factors[8];
};

float updateTurboThrottle(CarPhysics *car, float throttle);

static inline int activeDiffMode(CarStateSub *state) {
    if (state->driverKind == 1 || state->pitState != 0) return 0;
    return state->transmissionMode;
}

static const float restSpeed = 0.0625f / 3.6f;
int nextGearState(CarPhysics *car, void *data);
extern void setCarGear(unsigned, unsigned);
extern SplineTable airDragTable;
extern float airDensity[16];
int checkCarMode(CarPhysics *car);

static inline void integrateDriveSub(CarStateSub *state, int stop, float dt) {
    if (state->pitTimer != 0) {
        state->longitudinalForce = 0.0f;
        state->yawRate = 0.0f;
        state->velocity[0] = 0.0f;
        state->velocity[1] = 0.0f;
        return;
    }
    if (stop != 0) {
        return;
    }
    int halt = 0;
    if (state->stationaryHold != 0 || state->pitState == 8) {
        halt = 1;
    }
    if (state->vx > -1.0f / 3.6f && state->vx < 1.0f / 3.6f &&
        state->wheels[0].slipFactor == 0.0f && state->wheels[1].slipFactor == 0.0f &&
        state->wheels[2].slipFactor == 0.0f && state->wheels[3].slipFactor == 0.0f) {
        if ((state->wheels[0].locked & 2) || (state->wheels[1].locked & 2) ||
            (state->wheels[2].locked & 2) || (state->wheels[3].locked & 2)) {
            halt = 1;
        }
    }
    if (halt != 0) {
        state->yawRate = 0.0f;
        state->velocity[0] = 0.0f;
        state->velocity[1] = 0.0f;
        state->longitudinalForce = 0.0f;
        state->longitudinalAccel = 0.0f;
        state->f_4c8 = 0.0f;
        state->lateralGripLoad = 0.0f;
        state->vx = 0.0f;
        state->vy = 0.0f;
        return;
    }
    float ax = state->longitudinalAccel * dt;
    float ay = state->f_4c8 * dt;
    for (int i = 0; i < 2; ++i) {
        state->velocity[i] += ax * state->axes[0][i] + ay * state->axes[1][i];
    }
}

struct CarStateDragField {
    unsigned char pad00[0x398];
    float dragOut;
};

static inline float wheelGrip(CarParamsSub *params, int i, const WheelState *wheel) {
    int surface = wheel->surface;
    TireSurfaceParams *tire = params->tireSurface(i, surface);
    return tire->surfaceGrip[surface] * tire->loadGrip;
}

void resetWheelForces(CarPhysics *car);
void scaleWheelForces(CarPhysics *car);
void distributeDriveTorque(CarPhysics *car);
void updateAxleSpeeds(CarPhysics *car);

float driveSpeed(CarPhysics *car) {
    CarStateSub *state = &car->state;
    TransmissionParams *transmission = &car->params.transmission;
    float speed = 0.0f;
    switch (transmission->centerDiffType) {
    case 0: case 4: case 5: case 6:
        speed = state->axleSpeed[1];
        break;
    case 1: case 2:
        speed = state->axleSpeed[0];
        break;
    case 3:
        speed = (state->axleSpeed[0] + state->axleSpeed[1]) * 0.5f;
        break;
    case 7:
        speed = state->axleSpeed[1] + transmission->split * (state->axleSpeed[0] - state->axleSpeed[1]);
        break;
    }
    return speed;
}

float positiveGearSpeed(CarPhysics *car) {
    CarStateSub *state = &car->state;
    float result = driveSpeed(car) * ((GearSpeedTable *)car)->factors[state->f_436];
    if (result <= 0.0f) result = 0.0f;
    return result;
}

void updateEngineRpm(CarPhysics *car) {
    CarStateSub *state = &car->state;
    int rpm = (int)(state->engineSpeed * 60.0f / 6.2831855f);
    int minimum = car->params.engine.idleRpm - 1;
    if (rpm < minimum)
        rpm = minimum;
    state->engineRpm = rpm;
}

void updateShiftEngagement(CarPhysics *car) {
    CarStateSub *state = &car->state;
    TransmissionParams *trans = &car->params.transmission;
    switch (state->clutchState) {
    case 0:
        if (state->clutchEngagement != 0.0f) {
            if ((state->vx > 2.777778f && state->f_436 != 0) ||
                (state->vx < -2.777778f && state->f_436 == 0)) {
                if (state->appliedThrottle > 0.25f) {
                    state->clutchState = 2;
                }
            } else if (trans->shiftMarginRpm < state->engineRpm) {
                state->clutchState = 2;
            } else {
                state->clutchEngagement = 0.0f;
            }
        }
        break;
    case 1:
        if (state->clutchEngagement == 0.0f) {
            state->clutchState = 0;
        }
        break;
    }
    if (state->clutchState == 2 || state->clutchState == 3) {
        int mode = 0;
        if (state->driverKind != 1 && state->pitState == 0) {
            mode = state->transmissionMode;
        }
        state->shiftStartEngineSpeed = state->engineSpeed;
        float target = positiveGearSpeed(car);
        state->shiftTargetEngineSpeed = target;
        if (mode != 3 && mode != 6 && state->clutchState == 3) {
            if (target < state->shiftStartEngineSpeed) {
                state->appliedThrottle = 0.0f;
            } else {
                state->appliedThrottle = 1.0f;
            }
        }
    }
}

void sampleAxleForces(CarPhysics *car) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    state->shiftStartEngineSpeed = state->shiftTargetEngineSpeed = 0.0f;
    updateShiftEngagement(car);
    for (unsigned i = 0; i < 4; ++i)
        state->orientation[i].resistance = state->wheels[i].brakeLevel * params->brakeTorque[i >> 1];
    float handBrake = state->handBrakeInput * params->handBrakeTorque;
    for (unsigned i = 2; i < 4; ++i) state->orientation[i].resistance += handBrake;
    for (unsigned i = 0; i < 4; ++i) {
        WheelState *wheel = &state->wheels[i];
        unsigned char locked = 0;
        if (state->orientation[i].resistance != 0.0f) locked = 2;
        if (wheel->load == 0.0f) locked |= 1;
        wheel->locked = locked;
    }
}

float tireSpeedScale(int mode, float speed) {
    float scale = 1.0f;
    if (defaultCarOptions.slipScaleEnable[mode] != 0) {
        float minScale = (float)defaultCarOptions.slipScaleMin[mode] * 0.01f;
        float maxSpeed = (float)defaultCarOptions.slipScaleSpeed[mode] * (1.0f / 3.6f);
        float span = scale - minScale;
        if (speed < 0.0f) {
            speed = -speed;
        }
        if (speed < maxSpeed) {
            scale = minScale + span * speed / maxSpeed;
        }
    }
    return scale;
}

void updateLateralForce(TireForces *forces, WheelState *wheel, float speed) {
    float wheelSpeed = wheel->rollingSpeed;
    float slip, scale;
    forces->driving = 0;
    if (wheelSpeed > -restSpeed && wheelSpeed < restSpeed) {
        scale = tireSpeedScale(0, wheel->longitudinalSpeed);
        if (speed > wheelSpeed) {
            forces->direction = -1;
            slip = 1.0f;
        } else if (speed < wheelSpeed) {
            forces->direction = 1;
            slip = 1.0f;
        } else {
            slip = 0.0f;
            forces->direction = 0;
        }
        forces->driving = -1;
    } else {
        slip = 0.0f;
        if (wheelSpeed > 0.0f) {
            if (speed <= wheelSpeed) {
                float excess = speed - wheelSpeed;
                scale = tireSpeedScale(1, wheel->longitudinalSpeed);
                slip = excess * scale / wheelSpeed;
                forces->direction = 1;
                forces->driving = 1;
            } else {
                scale = tireSpeedScale(0, wheel->longitudinalSpeed);
                if (!(speed < restSpeed && speed > -restSpeed)) {
                    slip = (speed - wheelSpeed) * scale / speed;
                }
                forces->direction = -1;
                forces->driving = -1;
            }
        } else {
            if (speed >= wheelSpeed) {
                float excess = speed - wheelSpeed;
                scale = tireSpeedScale(1, wheel->longitudinalSpeed);
                slip = excess * scale / wheelSpeed;
                forces->direction = -1;
                forces->driving = 1;
            } else {
                scale = tireSpeedScale(0, wheel->longitudinalSpeed);
                if (!(speed < restSpeed && speed > -restSpeed)) {
                    slip = (speed - wheelSpeed) * scale / speed;
                }
                forces->direction = 1;
                forces->driving = -1;
            }
        }
    }
    wheel->gripLoadScale = scale;
    if (slip > 1.0f) {
        slip = 1.0f;
    } else if (slip < -1.0f) {
        slip = -1.0f;
    }
    if (forces->driving == 0) {
        slip = 0.0f;
    } else {
        float reference;
        int limit;
        if (forces->driving < 0) {
            reference = speed;
            limit = defaultCarOptions.slipSpeedLimit[0];
        } else {
            reference = wheelSpeed;
            limit = defaultCarOptions.slipSpeedLimit[1];
        }
        if (limit) {
            float fadeSpeed = limit * (1.0f / 3.6f);
            if (reference < 0.0f) {
                reference = -reference;
            }
            if (reference < fadeSpeed) {
                slip *= reference / fadeSpeed;
            }
        }
    }
    wheel->slipInput = slip;
}

void updateLateralForces(CarPhysics *car) {
    TireForces *forces = car->state.orientation;
    WheelState *wheel = car->state.wheels;
    for (unsigned i = 0; i < 4; ++i, ++forces, ++wheel) {
        float angle = wheel->steer;
        float speed = raceSine(angle) * wheel->longitudinalSpeed;
        speed -= raceCosine(angle) * wheel->lateralSpeed;
        updateLateralForce(forces, wheel, speed);
    }
}

void sampleTireCurves(CarPhysics *car) {
    CarParamsSub *params = &car->params;
    WheelState *wheel = car->state.wheels;
    CarStateSub *state = &car->state;
    float *curve = &car->state.orientation[0].curve;
    for (unsigned i = 0; i < 4; ++i, curve += sizeof(TireForces) / sizeof(float), ++wheel) {
        TireSurfaceParams *tire = params->tireSurface(i, wheel->surface);
        SplineTable *first = &tire->resistanceCurve;
        SplineTable *second = &tire->gripCurve;
        float *slip = &wheel->tireSlip;
        float input = state->wheels[i].slipInput;
        first->evaluatePair(second, input, curve, slip);
    }
}

void updateAxleControl(CarPhysics *car) {
    CarStateSub *state = &car->state;
    for (unsigned i = 0; i < 4; ++i) {
        TireForces *forces = &state->orientation[i];
        WheelState *wheel = &state->wheels[i];
        float force = forces->curve * state->wheels[i].brakeForce;
        if (forces->direction < 0) force = -force;
        float scaled = wheel->gripLoadScale * force;
        float drive, side, scaledDrive, scaledSide;
        if (forces->driving > 0) {
            drive = force;
            scaledDrive = scaled;
            side = scaledSide = 0.0f;
        } else {
            side = force;
            scaledSide = scaled;
            drive = scaledDrive = 0.0f;
        }
        forces->longitudinal = scaledDrive;
        forces->lateral = scaledSide;
        if (defaultCarOptions.slipScaleEnable[0] == 2) wheel->sideForce = scaledSide;
        else wheel->sideForce = side;
        if (defaultCarOptions.slipScaleEnable[1] == 2) wheel->driveForce = scaledDrive;
        else wheel->driveForce = drive;
    }
}

void updateEngineCoupling(CarPhysics *car) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    TransmissionParams *trans = &car->params.transmission;
    EngineParams *engine = &car->params.engine;
    float dt = car->distanceScale;
    if (state->clutchState == 0) {
        float idle = engine->idleRpm * 0.10471976f;
        state->engineSpeed += updateTurboThrottle(car, state->appliedThrottle) * trans->invFlywheelInertia * dt;
        if (state->engineSpeed < idle) state->engineSpeed = idle;
    } else {
        float speed = positiveGearSpeed(car);
        if (state->clutchState == 1) {
            state->engineSpeed = speed;
        } else if (state->clutchState == 2 || state->clutchState == 3) {
            int mode = activeDiffMode(state);
            if ((mode == 3 || mode == 6) && state->clutchEngagement == 1.0f) {
                float axleSpeed = state->engineSpeed / trans->gearRatios[state->f_436];
                for (int i = 0; i < 2; ++i) {
                    state->axleSpeed[i] = axleSpeed;
                    float rolling = trans->tireRadius[i] * axleSpeed;
                    state->wheels[i * 2 + 1].rollingSpeed = rolling;
                    state->wheels[i * 2].rollingSpeed = rolling;
                }
                state->clutchState = 1;
            } else if ((state->shiftTargetEngineSpeed >= state->shiftStartEngineSpeed && state->engineSpeed >= speed) ||
                       (state->shiftTargetEngineSpeed <= state->shiftStartEngineSpeed && state->engineSpeed <= speed)) {
                state->clutchState = 1;
                state->shiftDelayFrames = raceFramesPerSecond / 5;
                state->engineSpeed = speed;
            }
            if (state->clutchState == 3) {
                if (state->shiftTargetEngineSpeed <= params->engine.idleRpm * 0.10471976f) state->clutchState = 0;
            }
            if (state->clutchState == 2 && state->f_42c > 0.75f) {
                if (state->engineSpeed < (params->engine.idleRpm + 500) * 0.10471976f) {
                    state->clutchState = 0;
                } else if (state->vx < 2.777778f && state->vx > -2.777778f) {
                    state->clutchState = 0;
                }
            }
        }
        if (state->engineSpeed < 0.0f) {
            state->engineSpeed = 0.0f;
        } else {
            float limit = (params->engine.revLimit + 10) * 0.10471976f;
            if (state->engineSpeed >= limit) state->engineSpeed = limit;
        }
    }
    updateEngineRpm(car);
}

void updateGearState(CarPhysics *car) {
    CarStateSub *state = &car->state;
    int gear = nextGearState(car, state->shiftInput);
    if (gear != -1) {
        if (state->clutchState) {
            if (gear && state->f_436) state->clutchState = 3;
            else state->clutchState = 2;
        }
        setCarGear((unsigned)state, gear);
    }
}

void integrateWheelSlip(CarPhysics *car) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    float dt = car->distanceScale;
    float airDrag = state->airDrag;
    float roadDrag = state->roadDragForce;
    float aeroDrag = state->aeroDrag;
    float oldAccel = state->longitudinalAccel;
    float oldSpeed = state->vx;
    float drive = 0.0f;
    for (int i = 0; i < 4; ++i) {
        drive += car->state.orientation[i].cosSteer * car->state.wheels[i].driveForce;
    }
    state->longitudinalForce = state->longitudinalForce + drive + airDrag;
    float wheelMass = 0.0f;
    for (int i = 0; i < 4; ++i) {
        if (!state->wheels[i].locked) wheelMass += params->transmission.wheelMoment[i >> 1];
    }
    if (wheelMass > 0.0f) state->invEffectiveMass = 1.0f / (wheelMass + params->mass);
    else state->invEffectiveMass = params->invMass;
    float accel = oldAccel + (state->longitudinalForce + roadDrag + aeroDrag) * state->invEffectiveMass;
    state->longitudinalAccel = accel;
    float speed = oldSpeed + accel * dt;
    state->vx = speed;
    if (speed != 0.0f) {
        float grip = 0.0f;
        const float *cosSteer = &state->orientation[0].cosSteer;
        WheelState *wheel = state->wheels;
        for (int i = 0; i < 4; ++i, ++wheel, cosSteer += sizeof(TireForces) / sizeof(float)) {
            float angle = wheel->slipDirection;
            grip += *cosSteer * wheel->sideForce;
            grip -= raceCosine(angle) * wheel->slipLateral;
            grip -= raceSine(angle) * wheel->slipLongitudinal;
        }
        float slowing = grip * state->invEffectiveMass;
        float next = state->vx + slowing * dt;
        if (state->vx * next > 0.0f) {
            state->longitudinalForce += grip;
            state->longitudinalAccel += slowing;
        } else {
            state->longitudinalAccel += state->inverseStep * -state->vx;
            next = 0.0f;
        }
        state->vx = next;
    }
}

float foldSlipAngle(float angle, float *direction) {
    float sign = 1.0f;
    float value;
    if (angle < -1.5707964f) value = angle + 3.1415927f;
    else if (angle < 0.0f) {
        sign = -1.0f;
        value = -angle;
    } else if (angle < 1.5707964f) value = angle;
    else {
        sign = -1.0f;
        value = 3.1415927f - angle;
    }
    *direction = sign;
    return value;
}

float lowSpeedCreepForce(WheelState *wheel) {
    if (wheel->brakeForce == 0.0f) return 0.0f;
    float rolling = wheel->rollingSpeed;
    float slip = wheel->longitudinalSpeed - rolling;
    if (rolling < -5.0f / 3.6f || rolling > 5.0f / 3.6f) return 0.0f;
    if (slip < -2.0f / 3.6f || slip > 2.0f / 3.6f) return 0.0f;
    float angle = wheel->steer;
    float side = raceSine(angle) * wheel->lateralSpeed;
    float slide = side + raceCosine(angle) * wheel->longitudinalSpeed;
    if (slide > 4.0f / 3.6f || slide < -4.0f / 3.6f) return 0.0f;
    rolling *= 1.1309733f;
    return raceCosine(slide * 2.8274333f) * raceSine(rolling) * wheel->brakeForce;
}

void calculateSlipAngles(CarPhysics *car) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    for (unsigned i = 0; i < 4; ++i) {
        WheelState *wheel = &state->wheels[i];
        TireForces *orientation = &state->orientation[i];
        TireSurfaceParams *tire = params->tireSurface(i, wheel->surface);
        orientation->slipAngle = 0.0f;
        if (wheel->slipFactor == 0.0f) {
            wheel->slipLateral = 0.0f;
            wheel->slipLongitudinal = 0.0f;
        } else {
            float motion = wheel->slipDirection;
            float heading = wheel->steer;
            if (wheel->longitudinalSpeed < 0.0f) heading += 3.1415927f;
            heading = angleDifference(heading, motion);
            orientation->slipAngle = heading;
            float direction;
            float angle = foldSlipAngle(heading, &direction);
            float side = direction * tire->lateralCurve.evaluateLinear(angle);
            side *= wheel->slipFactor;
            float along = tire->longitudinalCurve.evaluateLinear(angle);
            along *= wheel->slipFactor;
            float total = EeMath::sqrt(side * side + along * along);
            if (total > wheel->tireSlip) {
                float scale = wheel->tireSlip / total;
                side *= scale;
                along *= scale;
            }
            wheel->slipLateral = side * wheel->brakeForce;
            wheel->slipLongitudinal = along * wheel->brakeForce;
        }
    }
}

void integrateTireForces(CarPhysics *car, int stop) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    float dt = car->distanceScale;
    if (stop) {
        state->f_4c8 = 0.0f;
        state->lateralGripLoad = 0.0f;
        return;
    }
    unsigned i;
    WheelState *wheel;
    float side[4], along[4];
    side[0] = -params->halfTrack[0];
    side[1] = params->halfTrack[0];
    along[1] = along[0] = params->axleDistance[0];
    side[2] = -params->halfTrack[1];
    side[3] = params->halfTrack[1];
    along[3] = along[2] = -params->axleDistance[1];
    float force = 0.0f, moment = 0.0f;
    for (i = 0; i < 4; ++i) {
        wheel = &state->wheels[i];
        TireForces *orientation = &state->orientation[i];
        float angle = wheel->slipDirection;
        float lateral = wheel->slipLateral;
        float grip = wheel->driveForce + wheel->sideForce;
        float sine = raceSine(angle);
        float cosine = raceCosine(angle);
        float y = -sine * lateral, x = -cosine * lateral;
        y += cosine * wheel->slipLongitudinal;
        x += -sine * wheel->slipLongitudinal;
        float creep = lowSpeedCreepForce(wheel);
        y -= orientation->cosSteer * creep;
        x -= orientation->sinSteer * creep;
        y -= orientation->sinSteer * grip;
        x += orientation->cosSteer * grip;
        force += y;
        moment += side[i] * x - along[i] * y;
    }
    state->yawAcceleration = moment * params->invYawInertia;
    state->yawRate += state->yawAcceleration * dt;
    if (state->yawRate > 6.2831855f) state->yawRate = 6.2831855f;
    else if (state->yawRate < -6.2831855f) state->yawRate = -6.2831855f;
    float accel = (force - state->lateralDragForce) * params->invMass;
    state->f_4c8 = accel;
    float grip = 0.0f;
    for (i = 0; i < 4; ++i) {
        grip += wheelGrip(params, i, &state->wheels[i]);
    }
    state->lateralGripLoad = accel * 4.0f / grip;
}

void integrateDriveState(CarPhysics *car, int stop) {
    integrateDriveSub(&car->state, stop, car->distanceScale);
}

void accumulateTireWear(CarPhysics *car) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    float dt = car->distanceScale;
    FreshTireState *fresh = &car->conductor->freshTire;
    int wearActive = (fresh->maxWear != 0.0f);
    if (!wearActive) return;
    int i;
    for (i = 0; i < 4; ++i) state->wheels[i].wearRateByte = 0;
    if (state->pitFlags & 0x10) return;
    for (i = 0; i < 4; ++i) {
        WheelState *wheel = &state->wheels[i];
        int axle = i >> 1;
        int surface = wheel->surface;
        if (surface == 1) continue;
        float load = wheel->load;
        if (load == 0.0f) continue;
        load = params->suspBias[axle] + load * params->suspScale[axle];
        if (load < 0.0f) load = 0.0f;
        TireSurfaceParams *tire = params->tireSurface(i, surface);
        float rate = wheel->surfaceScaleX;
        if (rate > fresh->maxWearRate) rate = fresh->maxWearRate;
        rate *= tire->wearRate;
        wheel->tireWear += rate * load * dt;
        rate *= 255.0f;
        if (rate > 255.0f) rate = 255.0f;
        wheel->wearRateByte = (int)rate;
    }
}

void checkCarPitNeed(CarPhysics *car) {
    CarStateSub *state = &car->state;
    DynamicsConductor *conductor = car->conductor;
    FreshTireState *fresh = &conductor->freshTire;
    int reason = 0;
    if (!conductor->v39()) {
        return;
    }
    if (state->pitFlags & 8) {
        return;
    }
    int wearActive = (fresh->maxWear != 0.0f);
    if (wearActive) {
        for (int i = 0; i < 4; ++i) {
            WheelState *w = &state->wheels[i];
            if (w->tireWear < 0.0f) {
                continue;
            }
            if (w->wearGripFactor < fresh->pitThreshold) {
                reason = 1;
                break;
            }
        }
    }
    if (checkCarMode(car) == 4) {
        for (int i = 0; i < 4; ++i) {
            WheelState *w = &state->wheels[i];
            if (w->needRepair != 0) {
                reason |= 2;
                break;
            }
        }
    }
    if (reason != 0) {
        state->pitFlags |= 4;
        if (state->driverKind == 2) {
            state->pitFlags |= 8;
        } else if (state->driverKind == 1) {
            if (car->conductor->isReplay != 3 || (reason & 2)) {
                state->pitFlags |= 8;
            }
        }
    }
}

void updateSpeedCurve(CarPhysics *car) {
    CarStateSub *state = &car->state;
    state->roadDragForce = 0.0f;
    float vx = state->vx;
    state->longitudinalForce = 0.0f;
    state->lateralDragForce = 0.0f;
    state->longitudinalAccel = 0.0f;
    reinterpret_cast<CarStateDragField *>(state)->dragOut = 0.0f;
    float sum = 0.0f;
    for (int i = 0; i < 4; ++i) {
        sum += state->wheels[i].load * airDensity[state->wheels[i].surface];
    }
    if (vx > 0.0f) {
        reinterpret_cast<CarStateDragField *>(state)->dragOut = -airDragTable.evaluateLinear(vx) * sum;
    } else {
        reinterpret_cast<CarStateDragField *>(state)->dragOut = airDragTable.evaluateLinear(-vx) * sum;
    }
}

void stepDrivetrain(CarPhysics *car) {
    sampleAxleForces(car);
    updateSpeedCurve(car);
    sampleTireCurves(car);
    updateAxleControl(car);
    calculateSlipAngles(car);
    integrateWheelSlip(car);
    resetWheelForces(car);
    scaleWheelForces(car);
    distributeDriveTorque(car);
    updateAxleSpeeds(car);
    updateEngineCoupling(car);
    updateGearState(car);
    CarStateSub *state = &car->state;
    int unloaded = 1;
    if (state->wheels[0].load + state->wheels[1].load + state->wheels[2].load + state->wheels[3].load != 0.0f)
        unloaded = 0;
    integrateTireForces(car, unloaded);
    integrateDriveState(car, unloaded);
}

float peakSlipAngle(TireSurfaceParams *tire) {
    float best = 0.0f;
    int degrees = 90;
    for (int i = 0; i <= 45; ++i) {
        float direction;
        float angle = foldSlipAngle(i * 0.017453292f - 0.0f, &direction);
        float force = tire->lateralCurve.evaluateLinear(angle) * direction;
        if (force > best) {
            best = force;
            degrees = i;
        }
    }
    return degrees * 0.017453292f;
}
