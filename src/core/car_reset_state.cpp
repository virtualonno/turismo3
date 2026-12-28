#include <new>
#include "core/race/car_physics.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/orientation.h"
#include "core/race/grid_entry.h"
#include "core/system/unit_arena_64.h"

void setCarGear(unsigned int param_0, unsigned int param_1);

struct WheelContactState {
    char prefix[28];
    int travelSpeed;
    char reserved[9];
    unsigned char surface;
    short pad;
    int flags, scaleX;
    float scaleY;
    int phase;
    char motion[36];
    int bumps[4], spring, damper;
    char forces[32];
    int slip, skid;
    float wear;
};

float sceneAtan2(float y, float x);
extern "C" void updateWheelMotion(CarPhysics *car);
int selectDriverGear(CarPhysics *car, float speed);
struct CourseLineAccessor;
struct DriverControls;
float raceCosine(float angle);
float raceSine(float angle);
void initDriverLineState(CarControl *control, unsigned index, int type);
void applyPitDriveAdjust(CarControl *control, int index);
void applyRaceDriveAdjust(CarControl *control);
void updateRatio(float *dst, const float *src);
void resetCarControlLine(CarControl *control, int line);
void getReverseRunPointInfo(CourseLineAccessor *accessor, int idx, float *outPos, float *outDir, int *outSide);
void setCarDriverControlMode(unsigned int param_0, unsigned int param_1);

struct CarResetFlags {
    unsigned char reservedA[1001];
    unsigned char modeFlag;
    unsigned char reservedB[330];
    unsigned char resetPending;
};

void setCarDriverKind(unsigned int param_0, unsigned int param_1) {
    struct CarResetFlags *val_1;

    val_1 = (struct CarResetFlags *)param_0;
    val_1->modeFlag = param_1;
    val_1->resetPending = 0;
    return;
}

struct GridEntryList {
    unsigned int header[2];
    GridEntry **entries;
};

struct GridSession {
    unsigned char reserved[0x18];
    GridEntryList *list;
    unsigned char pad1c[0x38 - 0x1c];
    RaceCourse *course;
};

enum CarStart {
    StartOnGrid = 0,
    StartFlying = 1,
    StartPitLane = 2,
    StartPitCountdown = 3,
    StartRolling = 4,
    StartFollowLine = 5,
    StartPitBox = 6,
    StartPitService = 7,
    StartHeld = 8
};

extern "C" {

void updateCarStep(CarPhysics *car);
void applyDriverLine(DriverControls *driver);

void setCarModeFlag(CarStateSub *state, int flag) {
    switch (state->driverKind) {
    case 0: state->transmissionMode = flag; break;
    case 1: case 2: state->transmissionMode = 0; break;
    }
}

}

void initWheelWear(CarPhysics *car) {
    for (int i = 0; i < 4; ++i) {
        WheelState *wheel = &car->state.wheels[i];
        wheel->tireHeatLevel = 0;
        wheel->wearRateByte = 0;
        wheel->tireWear = 0.0f;
        wheel->wearGripFactor = 1.0f;
        wheel->wheelRotation = 0.0f;
        FreshTireState *fresh = &car->conductor->freshTire;
        int hasFresh = fresh->maxWear != 0.0f;
        if (hasFresh) {
            float wear = car->conductor->freshTire.wear;
            wheel->tireWear = wear;
            if (wear < 0.0f) {
                wheel->tireHeatLevel = -63;
            } else {
                wheel->tireHeatLevel = 0;
            }
            wheel->wearGripFactor = 1.0f - fresh->loss;
        }
    }
}

void resetWheelState(CarStateSub *state) {
    WheelContactState *wheel = (WheelContactState *)state->wheels;
    for (int i = 0; i < 4; ++i, ++wheel) {
        wheel->flags = 0;
        wheel->surface = 255;
        wheel->scaleX = 0;
        wheel->scaleY = 1.0f;
        wheel->phase = 0;
        wheel->bumps[0] = wheel->bumps[1] = wheel->bumps[2] = wheel->bumps[3] = 0;
        wheel->travelSpeed = 0;
        wheel->spring = 0;
        wheel->damper = 0;
        wheel->slip = 0;
        wheel->skid = 0;
    }
}

// Drops the car onto the course at a point, settles its wheels on the road and
// takes its attitude from the ground beneath them.
int placeCar(CarPhysics *car, int hint, float x, float y, float z, float heading) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    CourseContact contact;
    float point[3];
    int i;
    int flagged = 0;

    point[0] = x;
    point[1] = y;
    point[2] = z;
    contact.x = point[0];
    contact.y = point[2];
    contact.z = -point[1];
    contact.hint = hint;
    RaceCourse *course = car->course;
    course->sample(&contact);
    float height = contact.height;
    state->position[0] = x;
    state->position[1] = y;
    state->courseHint = contact.hint;
    state->position[2] = height + params->bodyRestHeight;
    state->angles[pitchAxis] = 0.0f;
    state->angles[rollAxis] = 0.0f;
    state->angles[headingAxis] = heading;
    carAxes(state->axes[0], state->axes[1], state->axes[2], state->angles[pitchAxis], state->angles[rollAxis], state->angles[headingAxis]);
    point[2] = height;
    updateWheelMotion(car);

    for (i = 0;; ++i) {
        if (i >= 4) break;
        CourseContact *hit = &car->contacts[i];
        WheelState *wheel = &state->wheels[i];
        point[0] = state->position[0] + wheel->offset[0];
        point[1] = state->position[1] + wheel->offset[1];
        point[2] = state->position[2] + wheel->offset[2];
        hit->x = point[0];
        hit->y = point[2];
        hit->z = -point[1];
        hit->hint = state->courseHint;
        course = car->course;
        course->sample(hit);
        if (!hit->missed) {
            wheel->previousHeight = wheel->roadHeight = hit->height;
            wheel->surface = hit->surfaceType();
            wheel->material = hit->reserved;
            wheel->surfaceFlags = hit->secondary;
            if (hit->secondary & 1) ++flagged;
        } else {
            wheel->previousHeight = wheel->roadHeight = height + wheel->offset[2];
            wheel->surface = 0;
            wheel->material = 0;
            wheel->surfaceFlags = 0;
        }
    }
    state->pitFlags &= ~0x10;
    if (flagged && car->conductor->v39()) {
        state->pitFlags |= 0x10;
    }

    for (i = 0; i < 4; ++i) {
        WheelState *wheel = &state->wheels[i];
        int axle = i >> 1;
        wheel->brakeForce = wheel->load = params->axleWeight[axle] * 0.5f + params->suspension[axle].preload;
        wheel->speedForceEnabled = 0;
        wheel->travel = params->suspension[axle].referenceHeight;
        wheel->steer = params->wheelToe(i, 0.0f, 0.0f);
        wheel->camber = params->wheelCamber(i, 0.0f, 0.0f);
        wheel->lateralOffset = params->wheelX(i, 0.0f, 0.0f);
    }
    car->groundOrientation();
    state->angles[pitchAxis] = state->groundAngles[pitchAxis];
    state->angles[rollAxis] = state->groundAngles[rollAxis];
    state->angles[pitchAxis] += sceneAtan2(params->wheelOffset[0] - params->wheelOffset[1], params->wheelbase);
    carAxes(state->axes[0], state->axes[1], state->axes[2], state->angles[pitchAxis], state->angles[rollAxis], state->angles[headingAxis]);
    state->position[2] = state->groundPosition[2] + state->axes[2][2] * params->bodyRestHeight;
    updateWheelMotion(car);
    state->progress = car->conductor->carProgress(car);
    return 0;
}

void CarPhysics::clearFrameFlags() {
    CarStateSub *s = &state;
    s->lapInvalidFlags = 0;
    s->offTrackFrames = 0;
}

void CarPhysics::recordSpeed(float speed) {
    float *highest = &maxSpeed;
    float previous = *highest;
    this->speed = speed;
    meterSpeed = speed;
    if (previous < speed) *highest = speed;
}

void CarPhysics::resetState() {
    CarParamsSub *p = &this->params;
    CarStateSub *s = &this->state;

    for (unsigned int i = 0; i < 4; i++) {
        WheelState *w = &s->wheels[i];
        w->slipDirection = 0.0f;
        w->slipFactor = 0.0f;
        w->slipLongitudinal = 0.0f;
        w->slipLateral = 0.0f;
        w->driveForce = 0.0f;
        w->sideForce = 0.0f;
        w->longitudinalSpeed = 0.0f;
        w->lateralSpeed = 0.0f;
        w->rollingSpeed = 0.0f;
        w->locked = 0;
        w->gripLoadScale = 1.0f;
    }

    for (unsigned int i = 0; i < 2; i++) {
        s->axleFlag[i] = 0;
        if (p->transmission.diffType[i] == 3 || p->transmission.diffType[i] == 4) {
            s->axleFlag[i] = 1;
        }
        s->axleSpeed[i] = 0.0f;
    }

    s->centerDiffFlag = 0;
    if (p->transmission.centerDiffType >= 4 && p->transmission.centerDiffType <= 6) {
        s->centerDiffFlag = 1;
    }

    s->absDriveTorque = 0;
    s->timeScale = 1.0f;
    s->steerForceScale = 1.0f;
    s->steerAngle = 0;
    s->minSteerAngle = -p->maxSteerRad;
    s->maxSteerAngle = p->maxSteerRad;
    s->yawRate = 0.0f;
    s->steerVelocity = 0;
    s->draftInput = 0;
    s->draftLevel = 0;
    s->velocity[0] = 0.0f;
    s->velocity[1] = 0.0f;
    s->velocity[2] = 0.0f;
    s->f_523 = 0;
    s->f_428 = 0;
    s->appliedThrottle = 0;
    s->f_42c = 0;

    for (unsigned int i = 0; i < 4; i++) {
        s->wheels[i].brakeLevel = 0;
    }

    s->fullThrottleHold = 0;
    s->aiAccelerating = 0;
    s->boostGauge = 0;
    s->prevTurboThrottle = 0;
    s->turboThrottle = 0;
    s->turboRpmSecondary = 0;
    s->turboRpmPrimary = 0;
    s->peakTurboRpm = 0;
    s->blowoffLevel = 0;
    s->blowoffActive = 0;
    s->driveTorque = 0.0f;
    s->dragTorque = 0.0f;
    s->revCut = 0;
    clearFrameFlags();

    this->maxSpeed = 0.0f;
    float zero = this->maxSpeed;
    recordSpeed(zero);
    setCarGear(reinterpret_cast<unsigned int>(s), 1);

    CarTailSub *t = &this->tail;
    s->engineRpm = 0;
    s->asmAssistState = 0;
    s->tcsAssistState = 0;
    s->curbRumbleBase = zero;
    t->rumbleLarge = 0;
    this->tail.rumbleSmall = 0;
    t->forceFeedback = 128;
    this->steerInputCurrent = 0;
    this->steerInputPrevious = 0;
    s->filteredSteerForce = zero;
    s->steerForceHoldFrames = 0;
    s->turboWhineLevel = 0;
    s->chassisMotionLevel = 127;
    s->engineLoadLevel = 127;
    resetWheelState(s);

    s->vx = zero;
    s->vy = zero;
    s->clutchState = 0;
    s->clutchEngagement = zero;
    s->engineSpeed = zero;
    s->rollRate = zero;
    s->pitchRate = zero;
    s->bottomedWheelMask = 0;
    s->shiftDelayFrames = 0;
    if (s->driverKind == 1 || s->pitState != 0 || s->transmissionMode == 0 || s->transmissionMode == 2) {
        s->shiftDelayFrames = raceFramesPerSecond / 5;
    }
    s->manualShiftHoldFrames = 0;
    s->shiftDemandLevel = 0;
    s->shiftDemandCooldown = 0;
    s->shiftDemandTimer = 0;
    s->aeroDownforce[0] = 0.0f;
    s->aeroDownforce[1] = 0.0f;
    s->longitudinalAccel = 0.0f;
    s->f_4c8 = 0.0f;
    s->f_4cc = 0.0f;
    s->lateralGripLoad = 0;
    s->yawAcceleration = 0;
    s->steerSlipRatio = 0;
    s->roadDragForce = 0.0f;
    s->lateralDragForce = 0.0f;
    s->longitudinalForce = 0.0f;
}

void setCarSpeed(CarPhysics *car, float speed) {
    CarParamsSub *params = &car->params;
    CarStateSub *state = &car->state;
    EngineParams *engine = &params->engine;
    TransmissionParams *trans = &params->transmission;
    int i;
    state->yawRate = 0.0f;
    for (i = 0; i < 3; ++i)
        state->velocity[i] = state->axes[0][i] * speed;
    car->recordSpeed(speed);
    setCarGear(reinterpret_cast<unsigned int>(state), selectDriverGear(car, speed));
    state->engineSpeed = speed * trans->ratios[state->f_436];
    if (state->engineSpeed < params->engine.idleRpm * 0.10471976f)
        state->engineSpeed = params->engine.idleRpm * 0.10471976f;
    else if (state->engineSpeed > params->engine.revLimit * 0.10471976f)
        state->engineSpeed = params->engine.revLimit * 0.10471976f;
    state->engineRpm = (int)(state->engineSpeed * 60.0f / 6.2831855f);
    if (params->engine.boostLimit != 0.0f) {
        float unused;
        state->turboRpmPrimary = state->engineRpm;
        if (params->engine.boost[1] > 0.0f)
            state->turboRpmSecondary = state->engineRpm;
        state->boostGauge = engine->limitedBoost(state->engineRpm, state->engineRpm, &unused);
        state->prevTurboThrottle = 1.0f;
        state->turboThrottle = 1.0f;
        state->peakTurboRpm = state->engineRpm;
        state->blowoffLevel = 0.0f;
        state->blowoffActive = 0;
    }
    state->clutchState = 1;
    state->clutchEngagement = 1.0f;
    state->vx = speed;
    state->vy = 0.0f;
    for (i = 0; i < 4; ++i) {
        WheelState *wheel = &state->wheels[i];
        wheel->rollingSpeed = speed;
        wheel->longitudinalSpeed = speed;
    }
    for (i = 0; i < 2; ++i) {
        float radiusInv = trans->inverseRadius[i];
        state->axleSpeed[i] = radiusInv * speed;
    }
}

// Configures a race car's drivetrain, assists, track placement, initial sector
// index, and starting speed for grid, rolling, or pit-lane starts.
int setupCar(CarPhysics *car, CarEngineSpec *spec, int hint, float x, float y, float z, float heading,
             int driver, int modeFlag, int entry, int index, int start, int distance, int speedKmh,
             EngineCondition *condition) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    int result;
    DynamicsConductor *conductor = car->conductor;
    GridSession *session = (GridSession *)car->raceSession;

    if (!condition) {
        state->condition.reset();
    } else {
        car->setCondition(condition);
    }
    car->course = session->course;
    GridEntry *grid = session->list->entries[index];
    int assist = grid->assistLevel;
    if (assist >= 5) assist = 0;
    car->drivingRecord = grid->database;
    setCarDriverControlMode((unsigned int)car, assist);
    int enabled = session->list->entries[index]->stabilityAssist;
    if (!enabled) spec->driveFlags = 0;
    enabled = session->list->entries[index]->tractionAssist;
    if (!enabled) spec->tractionGainRaw = 0;
    state->isAiEntry = entry;
    state->carIndex = index;
    CarControl *control = &car->control;
    setCarDriverKind((unsigned int)state, driver);
    result = params->configure(spec, state->driverKind, 0, &conductor->limits, condition);
    initDriverLineState(control, params->courseLineType, conductor->getCourseIndex());
    if (state->driverKind) {
        applyPitDriveAdjust(control, params->courseLineType);
    } else {
        applyRaceDriveAdjust(control);
    }
    updateRatio((float *)control, (const float *)params);
    int behindLine = 0;
    setCarModeFlag(state, modeFlag);
    state->pitFlags = 0;

    if (start >= StartFlying && start <= StartFollowLine) {
        int side = conductor->queryCourseLineSpan((int)&hint, (int)&x, (int)&y, (int)&z, (int)&heading, distance);
        if (!side) {
            start = StartOnGrid;
        } else if (side < 0) {
            behindLine = 1;
        }
    } else if (start == StartPitBox || start == StartPitService) {
        float position[3];
        float direction[3];
        getReverseRunPointInfo((CourseLineAccessor *)&car->conductor->pitLane, index, position, direction, &hint);
        x = position[0];
        y = position[1];
        z = position[2];
        heading = direction[2];
    }
    if (start == StartOnGrid || start == StartHeld) {
        float front = params->axlePos[0];
        x += front * raceCosine(heading);
        y -= front * raceSine(heading);
    }
    placeCar(car, hint, x, y, z, heading);
    state->resetFilters();
    car->resetState();
    initWheelWear(car);
    updateCarStep(car);

    state->lapAdjustment = 0;
    state->markerIndex = 0;
    if (behindLine) {
        state->sectorIndex = 0;
        state->f_434 = 0;
    } else {
        int last = car->conductor->sectorCount() - 1;
        state->sectorIndex = last;
        for (int i = 0; i < last; ++i) {
            if (state->progress < car->conductor->sectorDistance(i)) {
                state->sectorIndex = i;
                break;
            }
        }
        if (start == StartPitBox) {
            if (state->progress > car->conductor->courseLength() * 0.5f) state->lapAdjustment = 1;
            state->sectorIndex = 0;
            state->f_434 = 0;
        } else if (state->sectorIndex == last) {
            state->sectorIndex = 0;
            state->f_434 = 0;
        } else {
            state->f_434 = 1;
        }
    }
    state->lapStartTime = 0;
    car->clearBestTime();
    state->stationaryHold = 0;
    state->pitTimer = 0;
    state->isFinished = 0;
    state->pitMessage = 0;
    state->pitMessageTimer = 0;
    state->pitBoxId = conductor->pitBoxIndex(index);
    state->racePosition = index + 1;

    int line = -1;
    if (start >= StartPitLane && start <= StartFollowLine) {
        line = 6;
    } else if (start != StartHeld && !state->driverKind) {
        line = 7;
    }
    resetCarControlLine(control, line);
    applyDriverLine((DriverControls *)control);
    if (start == StartPitBox || start == StartPitService) {
        car->approachPitBox();
        state->pitTimer = 2 * raceFramesPerSecond;
    }
    car->countdown = 0;
    if (!driver && ((start >= StartPitLane && start <= StartRolling) || start == StartHeld)) {
        car->preparePit();
        if (hasStartShiftDelay) state->shiftDelayFrames = raceFramesPerSecond / 5;
        if (start == StartPitCountdown) {
            car->countdown = 3 * raceFramesPerSecond;
        } else if (start == StartHeld) {
            car->countdown = 5 * raceFramesPerSecond;
        }
    }
    float speed;
    if (start == StartRolling) {
        speed = control->lineSpeed;
    } else {
        speed = speedKmh * 0.2777778f;
    }
    if (speed != 0.0f) setCarSpeed(car, speed);
    return result;
}
