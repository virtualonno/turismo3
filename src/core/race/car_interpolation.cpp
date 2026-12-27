#include "gt3/compiler.h"
#include "core/race/map_car.h"
#include "core/race/dynamics_conductor.h"
#include <string.h>
#include "core/race/car_physics.h"
#include "core/race/orientation.h"
#include "core/race/frame_samples.h"

struct DriverLine;
unsigned long long conductorCountdownFrames(unsigned);
unsigned long long conductorIsCourseIndexOne(unsigned);

struct RaceViewValues {
    unsigned reserved;
    unsigned race;
    unsigned char pad[0x1388 - 8];
    float value;
};

extern "C" void pitEventHook(CarControl *control);
void applyPitDriveAdjust(CarControl *control, int index);
extern void enterCarPitExitState(unsigned int car);
struct DriverLineState;
void reducePitSpeed(DriverLineState *line);
void calculateWheelSpeedFactors(CarStateSub *state);
void integrateWheelForces(CarPhysics *car);
void measureSuspensionTravel(CarPhysics *car);
void updateWheelLoads(CarPhysics *car);
void updateCarAngles(CarPhysics *car);
void updateEngineWear(CarPhysics *car);
void updateChassisMotion(CarPhysics *car);
void updateHeadingDelta(CarStateSub *state);
void updateCoursePosition(CarPhysics *car);

extern "C" {

void bindDriverLine(DriverLine *line, DynamicsConductor *race, CarPhysics *car);
void updateWheelSpeeds(CarPhysics *car);
void updateWheelMotion(CarPhysics *car);
void resetMapCarSurfaces(CarPhysics *);
void emptyCarStepHook(CarPhysics *);

void initializePhysicsCar(CarPhysics *car, DynamicsConductor *race, unsigned id) {
    memset(car, 0, sizeof(*car));
    car->raceSession = id;
    car->conductor = race;
    bindDriverLine((DriverLine *)&car->control, race, car);
}

int hasRaceValue(RaceViewValues *view) {
    return (long long)conductorCountdownFrames(view->race) > 0;
}

}

extern "C" int getLapCount(CarPhysics *car) {
    CarStateSub *state = &car->state;
    int lap = state->f_434;
    car->conductor->v30();
    if (lap <= 0) lap = 1;
    else if (state->isFinished) --lap;
    return lap;
}

ee_u64 carIsInactive(unsigned int car) {
    return reinterpret_cast<CarPhysics *>(car)->state.isAiEntry != 0;
}

int reachedRaceLimit(CarPhysics *car) {
    DynamicsConductor *race = car->conductor;
    CarStateSub *state = &car->state;
    if (state->lapAdjustment) return 0;
    unsigned time = (unsigned)race->elapsedTicks / 3;
    unsigned limit = race->limits.minutes * 60000;
    int expired = 0;
    if (limit) expired = time >= limit;
    if (expired) return 1;
    int laps = race->v30();
    if (!laps) return 0;
    if (state->progress < race->courseLength() * 0.5f) ++laps;
    return state->f_434 >= laps;
}

void CarPhysics::setWheelLevels(float level) {
    for (int i = 3; i >= 0; --i)
        state.wheels[i].brakeLevel = level;
}

void CarPhysics::setLevel(float level) {
    state.f_42c = level;
    setWheelLevels(level);
}

void setPitRequest(CarPhysics *car, int request) {
    CarStateSub *s = &car->state;
    if (request == 4) {
        if (!(s->pitFlags & 0x10)) {
            request = 0;
        } else {
            request = 2;
        }
    }
    if (!s->isFinished) {
        s->isFinished = 1;
        if (s->pitState >= 2 && s->pitState <= 4) {
            return;
        }
    }
    if (!s->driverKind) {
        CarControl *ctrl = &car->control;
        pitEventHook(ctrl);
        applyPitDriveAdjust(ctrl, car->params.courseLineType);
    }
    switch (request) {
    case 3:
        reducePitSpeed((DriverLineState *)&car->control);
        car->preparePit();
        break;
    case 1:
        car->setPitState6();
        break;
    case 2:
        enterCarPitExitState((unsigned int)car);
        break;
    case 0:
    default:
        car->preparePit();
        break;
    }
}

// Keeps the last step's attitude and wheel samples, for drawing between steps.
void savePreviousPose(CarPhysics *car) {
    int i;
    CarStateSub *state = &car->state;
    for (i = 0; i < 3; ++i) {
        car->savedPose.angles[i] = state->angles[i];
    }
    for (i = 0; i < 2; ++i) {
        car->savedPose.groundAngles[i] = state->groundAngles[i];
    }
    for (i = 0; i < 4; ++i) {
        WheelState *wheel = &state->wheels[i];
        car->savedPose.wheelTravel[i] = wheel->travel;
        car->savedPose.wheelSteer[i] = wheel->steer;
        car->savedPose.wheelCamber[i] = wheel->camber;
        car->savedPose.wheelLateralOffset[i] = wheel->lateralOffset;
        car->savedPose.wheelOffset[i] = wheel->wheelOffset;
        car->savedPose.wheelRotation[i] = wheel->wheelRotation;
        car->savedPose.contactScale0[i] = car->contacts[i].scale[0];
        car->savedPose.contactScale1[i] = car->contacts[i].scale[1];
        car->savedPose.contactPos[i][0] = car->contacts[i].x;
        car->savedPose.contactPos[i][1] = (state->wheels + i)->previousHeight;
        car->savedPose.contactPos[i][2] = car->contacts[i].z;
        car->savedPose.wheelWearScale[i] = wheel->wearScale;
    }
    car->savedPose.headingOffset = state->headingOffset;
    car->savedPose.pitchOffset = state->pitchOffset;
    car->savedPose.progress = state->progress;
}

void saveCarPose(CarPhysics *car) {
    CarStateSub *state = &car->state;
    float dt = car->distanceScale;
    if (state->angles[headingAxis] >= 6.2831855f) {
        state->angles[headingAxis] -= 6.2831855f;
        car->savedPose.angles[2] -= 6.2831855f;
    } else if (state->angles[headingAxis] <= -6.2831855f) {
        state->angles[headingAxis] += 6.2831855f;
        car->savedPose.angles[2] += 6.2831855f;
    }
    for (int i = 0; i < 4; ++i) {
        WheelState *wheel = &state->wheels[i];
        float delta = wheel->rollingSpeed * car->params.transmission.inverseRadius[i >> 1] * dt;
        if (state->stationaryHold) {
            delta = 0.0f;
        }
        float offset = wheel->wheelOffset + delta;
        while (offset >= 6.2831855f) {
            offset -= 6.2831855f;
            car->savedPose.wheelOffset[i] -= 6.2831855f;
        }
        while (offset <= -6.2831855f) {
            offset += 6.2831855f;
            car->savedPose.wheelOffset[i] += 6.2831855f;
        }
        wheel->wheelOffset = offset;
    }
    CarParamsSub *params = &car->params;
    float height = params->centerOfMassOffset;
    car->savedPose.prevPos[0] = car->savedPose.interpolatedPos[0];
    car->savedPose.prevPos[1] = car->savedPose.interpolatedPos[1];
    car->savedPose.prevPos[2] = car->savedPose.interpolatedPos[2];
    car->savedPose.interpolatedPos[0] = state->position[0] - height * state->axes[0][0];
    car->savedPose.interpolatedPos[1] = state->position[2] - height * state->axes[0][2];
    car->savedPose.interpolatedPos[2] = -(state->position[1] - height * state->axes[0][1]);
    car->savedPose.prevGroundPos[0] = car->savedPose.interpolatedGroundPos[0];
    car->savedPose.prevGroundPos[1] = car->savedPose.interpolatedGroundPos[1];
    car->savedPose.prevGroundPos[2] = car->savedPose.interpolatedGroundPos[2];
    car->savedPose.interpolatedGroundPos[0] = state->groundPosition[0] - height * state->groundAxes[0][0];
    car->savedPose.interpolatedGroundPos[1] = state->groundPosition[2] - height * state->groundAxes[0][2];
    car->savedPose.interpolatedGroundPos[2] = -(state->groundPosition[1] - height * state->groundAxes[0][1]);
    car->savedPose.prevBrakeFactor = car->savedPose.brakeFactor;
    float factor = 0.5f - (state->steerAngle / params->maxSteerRad) * 0.5f;
    if (factor < 0.0f) {
        factor = 0.0f;
    } else if (factor > 1.0f) {
        factor = 1.0f;
    }
    car->savedPose.brakeFactor = factor;
}

void stepCarMotion(CarPhysics *car) {
    CarStateSub *state = &car->state;
    updateWheelSpeeds(car);
    calculateWheelSpeedFactors(state);
    car->sampleRoad();
    car->updateTravel();
    car->updateSuspension();
    integrateWheelForces(car);
    measureSuspensionTravel(car);
    updateWheelLoads(car);
    updateCarAngles(car);
    updateEngineWear(car);
    emptyCarStepHook(car);
    updateChassisMotion(car);
    resetMapCarSurfaces(car);
    updateHeadingDelta(state);
    updateWheelMotion(car);
    carAxes(state->axes[0], state->axes[1], state->axes[2], state->angles[pitchAxis], state->angles[rollAxis], state->angles[headingAxis]);
    car->groundOrientation();
    car->updateSpeed();
    saveCarPose(car);
    updateCoursePosition(car);
}

int carModeStatus(CarPhysics *car) {
    return car->conductor->v29(car);
}

int carGreenLampState(unsigned int car) {
    return reinterpret_cast<CarPhysics *>(car)->state.asmAssistState;
}

int carAmberLampState(unsigned int car) {
    return reinterpret_cast<CarPhysics *>(car)->state.tcsAssistState;
}

int CarPhysics::oilWarning() {
    return state.condition.oilWarning();
}

int carRedLampState(unsigned int car) {
    return 0.25f < reinterpret_cast<CarPhysics *>(car)->state.handBrakeInput ? 1 : 0;
}

float MapCar::currentX() const {
    return positionX(clock->fraction);
}

float MapCar::currentY() const {
    return positionY(clock->fraction);
}

float MapCar::currentZ() const {
    return positionZ(clock->fraction);
}

float MapCar::positionX(float t) const {
    t += timeOffset;
    return nextPosition[0] * t + position[0] * (1.0f - t);
}

float MapCar::progress(float t) const {
    t += timeOffset;
    return nextProgress * t + state.progress * (1.0f - t);
}

float MapCar::positionY(float t) const {
    t += timeOffset;
    return nextPosition[1] * t + position[1] * (1.0f - t);
}

float MapCar::positionZ(float t) const {
    t += timeOffset;
    return nextPosition[2] * t + position[2] * (1.0f - t);
}

float MapCar::pitch(float t) const {
    t += timeOffset;
    return nextRotation[0] * t + state.angles[pitchAxis] * (1.0f - t);
}

float MapCar::roll(float t) const {
    t += timeOffset;
    return nextRotation[1] * t + state.angles[rollAxis] * (1.0f - t);
}

float MapCar::heading(float t) const {
    t += timeOffset;
    return nextRotation[2] * t + state.angles[headingAxis] * (1.0f - t);
}

float MapCar::angleX(float t) const {
    t += timeOffset;
    return nextAngles[0] * t + angles[0] * (1.0f - t);
}

float MapCar::angleY(float t) const {
    t += timeOffset;
    return nextAngles[1] * t + angles[1] * (1.0f - t);
}

float MapCar::angleZ(float t) const {
    t += timeOffset;
    return nextAngles[2] * t + angles[2] * (1.0f - t);
}

float MapCar::groundPitch(float t) const {
    t += timeOffset;
    return nextGroundPitch * t + state.groundAngles[pitchAxis] * (1.0f - t);
}

float MapCar::groundRoll(float t) const {
    t += timeOffset;
    return nextGroundRoll * t + state.groundAngles[rollAxis] * (1.0f - t);
}

float MapCar::headingAngle(float t) const {
    t += timeOffset;
    return nextRotation[2] * t + state.angles[headingAxis] * (1.0f - t);
}

float mapCarClearance(const MapCar *car, float t) {
    t += car->timeOffset;
    float y = car->positionY(t);
    float height = y - car->angleY(t);
    if (height < 0.0f) height = 0.0f;
    return height;
}

extern "C" {

float raceModeValue(RaceViewValues *view) {
    return conductorIsCourseIndexOne(view->race) ? 0.0f : view->value;
}

}

float MapCar::wheelOffset(int i, float t) const {
    t += timeOffset;
    return nextOffset[i] * t + state.wheels[i].lateralOffset * (1.0f - t);
}

float MapCar::wheelHeight(int i, float t) const {
    t += timeOffset;
    float travel = nextTravel[i] * t + state.wheels[i].travel * (1.0f - t);
    return params.suspension[i >> 1].restHeight - travel;
}

float carWheelLongitudinalOffset(unsigned int car, unsigned int wheel) {
    float x = ((CarPhysics *)car)->params.wheelbase * 0.5f;
    if ((int)wheel >> 1) {
        x = -x;
    }
    return -x;
}

float MapCar::wheelSteer(int i, float t) const {
    t += timeOffset;
    return nextSteer[i] * t + state.wheels[i].steer * (1.0f - t);
}

float MapCar::wheelCamber(int i, float t) const {
    t += timeOffset;
    return nextCamber[i] * t + state.wheels[i].camber * (1.0f - t);
}

float wheelOffsetSample(const WheelSamples *car, int wheel, float t) {
    t += car->timeOffset;
    float offset = car->state.wheels[wheel].wheelOffset;
    return car->nextOffset[wheel] * t + offset * (1.0f - t);
}

float MapCar::contactScaleX(int i, float t) const {
    t += timeOffset;
    return nextScaleX[i] * t + contacts[i].scale[0] * (1.0f - t);
}

float MapCar::contactScaleY(int i, float t) const {
    t += timeOffset;
    return nextScaleY[i] * t + contacts[i].scale[1] * (1.0f - t);
}

void interpolateContact(const MapCar *car, float *out, int i, float t) {
    t += car->timeOffset;
    float current = 1.0f - t;
    out[0] = car->nextContact[i][0] * t + car->contacts[i].x * current;
    out[1] = car->nextContact[i][1] * t + car->state.wheels[i].previousHeight * current;
    out[2] = car->nextContact[i][2] * t + car->contacts[i].z * current;
}

float MapCar::wheelWearScale(int i, float t) const {
    t += timeOffset;
    float wear = nextWear[i] * t + state.wheels[i].wearScale * (1.0f - t);
    return wear * 0.5f + 0.5f;
}

float MapCar::sampleValue(float t) const {
    t += timeOffset;
    return nextSample * t + sample * (1.0f - t);
}

// The two filter channels blend the previous sample in double precision.
float interpolateHeadingFilter(const MapCar *car, float t) {
    t += car->timeOffset;
    const CarStateSub *state = &car->state;
    return car->nextHeadingOffset * t + state->headingOffset * (1.0 - t);
}

float interpolateHeadingVelocity(const MapCar *car, float t) {
    t += car->timeOffset;
    const CarStateSub *state = &car->state;
    return car->nextPitchOffset * t + state->pitchOffset * (1.0 - t);
}

int CarPhysics::normalMode() const {
    const CarStateSub *s = &state;
    if (s->isAiEntry)
        return 0;
    return !s->driverKind;
}
