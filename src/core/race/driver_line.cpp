#include "gt3/compiler.h"
#include "core/graphics/ee_math.h"
#include "core/ai/course_line.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/car_physics.h"
#include "core/race/driver_line.h"
#include "core/race/car_status.h"
#include <new>
#include "core/system/unit_arena_64.h"

struct CourseLineAccessor;
int selectCourseLine(CourseLineAccessor *self, int lineId);
void evalRunLinePos(CourseLineAccessor *accessor, int line, int flag, float progress, float *x, float *y, float *z);
struct DriverLine;
void resetIndexPair(signed char *p);
extern "C" void driverAdjustmentsReset(void);

static int kRunLineSearchOrder[3] = { 6, 2, 1 };

extern "C" {
void driverLineAdjusted(int);
void driverSpeedAdjusted(int);
void selectDriverLine(DriverLine *, int);
void refreshDriverLine(DriverLine *line);
}

void DriverLine::bind(DynamicsConductor *owner, CarPhysics *vehicle) {
    conductor = owner;
    car = vehicle;
    lane = &owner->pitLane;
}

extern "C" {

void bindDriverLine(DriverLine *line, DynamicsConductor *race, CarPhysics *car) {
    line->bind(race, car);
}

}

int findNearestCourseLine(CarControl *control) {
    int bestLine = 6;
    float bestDist = 100.0f;
    CarStateSub *state = &control->car->state;
    for (int i = 0; i < 3; ++i) {
        int want = kRunLineSearchOrder[i];
        int line = selectCourseLine(reinterpret_cast<CourseLineAccessor *>(control->lane), want);
        if (line != want) {
            continue;
        }
        float pos[3];
        evalRunLinePos(reinterpret_cast<CourseLineAccessor *>(control->lane), line, 0, state->progress,
                       &pos[0], &pos[1], &pos[2]);
        pos[0] -= state->position[0];
        pos[1] -= state->position[1];
        float dist = EeMath::sqrt(pos[0] * pos[0] + pos[1] * pos[1]);
        if (dist < bestDist) {
            bestDist = dist;
            bestLine = line;
        }
    }
    return bestLine;
}

void resetCarControlLine(CarControl *control, int line) {
    DriverLine *v = reinterpret_cast<DriverLine *>(control);
    v->steerMode = 0;
    float speed = v->car->params.topSpeed;
    v->previousSpeed = speed;
    v->speed = speed;
    int selected;
    if (line == -1) {
        selected = findNearestCourseLine(control);
    } else {
        selected = selectCourseLine(reinterpret_cast<CourseLineAccessor *>(v->lane), line);
    }
    int resolved = selectCourseLine(reinterpret_cast<CourseLineAccessor *>(v->lane), selected);
    selectDriverLine(v, resolved);
    v->pitGuided = 0;
    v->curveFrames = 0;
    v->lineAdjustment = 0;
    v->speedAdjustment = 0;
    driverAdjustmentsReset();
    int i = 7;
    unsigned char *p = reinterpret_cast<unsigned char *>(&v->ahead) + 7;
    do {
        *p-- = 0;
        --i;
    } while (i >= 0);
    *reinterpret_cast<int *>(&v->caution) = 0;
    v->laneTimer = 0;
    resetIndexPair(reinterpret_cast<signed char *>(control));
}

ee_u64 driverLineIsPitMode(unsigned int driverLine) {
    return reinterpret_cast<const DriverLine *>(driverLine)->index == 4;
}

ee_u64 driverLineRunPointCount(unsigned int driverLine, unsigned int runIndex) {
    const CourseLineAccessor *accessor =
        reinterpret_cast<const CourseLineAccessor *>(reinterpret_cast<const DriverLine *>(driverLine)->lane);
    return accessor->courseLines->lines[runIndex]->count;
}

ee_u64 driverLineRunPoints(unsigned int driverLine, unsigned int runIndex) {
    const CourseLineAccessor *accessor =
        reinterpret_cast<const CourseLineAccessor *>(reinterpret_cast<const DriverLine *>(driverLine)->lane);
    return reinterpret_cast<int>(accessor->courseLines->lines[runIndex]->points);
}

int adjustDriverLine(DriverLine *line, int delta) {
    line->lineAdjustment += delta;
    int value = line->lineAdjustment;
    if (value > 2) { line->lineAdjustment = 2; return 0; }
    if (value < -2) { line->lineAdjustment = -2; return 0; }
    refreshDriverLine(line);
    driverLineAdjusted(line->lineAdjustment);
    return 1;
}

int adjustDriverSpeed(DriverLine *line, int delta) {
    line->speedAdjustment += delta;
    int value = line->speedAdjustment;
    if (value > 2) { line->speedAdjustment = 2; return 0; }
    if (value < -2) { line->speedAdjustment = -2; return 0; }
    driverSpeedAdjusted(value);
    return 1;
}

extern "C" {

void selectDriverLine(DriverLine *line, int index) {
    line->index = index;
    line->previous = index;
    line->transition = 0.0f;
    refreshDriverLine(line);
}

}

int changeDriverLine(DriverLine *line, int requested, int immediate) {
    int index = selectCourseLine((CourseLineAccessor *)line->lane, requested);
    if (index == -1) return 0;
    if (!immediate) {
        line->previous = line->index;
        line->index = index;
        line->transition = 1.0f;
        refreshDriverLine(line);
    } else {
        selectDriverLine(line, index);
    }
    return 1;
}

void updateLaunchTarget(DriverState *driver, int frames) {
    CarPhysics *car = driver->car;
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    float bias = (signed char)car->state.racePosition;
    state->clutchEngagement = 0.0f;
    if (frames > raceFramesPerSecond / 5) {
        float dt = car->distanceScale;
        int accelerating = state->aiAccelerating;
        if (!accelerating) {
            if (state->engineRpm < params->transmission.shiftRpm * 3 / 4) {
                state->aiAccelerating = 1;
                accelerating = 1;
            }
        } else if (state->engineRpm >= params->transmission.shiftRpm * 15 / 16) {
            state->aiAccelerating = 0;
            accelerating = 0;
        }
        if (accelerating) {
            driver->target += dt * (5.0f - bias * 0.2f);
            if (driver->target > 1.0f) driver->target = 1.0f;
        } else {
            driver->target -= dt * (10.0f - bias * 0.4f);
            if (driver->target < 0.0f) driver->target = 0.0f;
        }
    } else {
        float error = (float)(state->engineRpm - params->transmission.shiftRpm) / params->engine.revLimit;
        driver->target = 0.625f - bias * 0.002f - (error + error);
        if (driver->target > 1.0f) driver->target = 1.0f;
        else if (driver->target < 0.0f) driver->target = 0.0f;
    }
}
