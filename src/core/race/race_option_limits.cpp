#include "ee_hw.h"
#include "core/race/dynamics_conductor.h"
#include "core/ai/course_line.h"
#include <new>
#include "core/system/unit_arena_64.h"

int canDriveCar(CarPhysics *car);
void postDrivingRecord(CarPhysics *car, int index, int time, int save);
int conductorCountdownFrames(unsigned int conductor);

extern "C" {
void storeReplayViewFrame(CarPhysics *, int index, float fraction, int remaining,
                          float marker, float progress);
void sectorLeaderHook(DynamicsConductor *conductor, int car);
void sectorTailCarHook(DynamicsConductor *conductor, int car);
void sectorUpdateHook(DynamicsConductor *conductor, int car);
void sectorGapHook(DynamicsConductor *conductor, int car, int gap);
void sendSectorGap(DynamicsConductor *conductor, int car, int gap);
void sendFinishGap(DynamicsConductor *conductor, int car, int gap);
}

static inline float ee_sqrtf(float x) {
    return ee_sqrt_s(x);
}

struct SectorHistory {
    char header[0xbaf8];
    int times[4][8];
    short last[4];
    unsigned char flags[4], active[4];
};

void resetSectorHistory(DynamicsConductor *race) {
    race->elapsedTicks = 0;
    SectorHistory *history = (SectorHistory *)race;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 8; ++j) history->times[i][j] = 0x157529ff;
        history->last[i] = -1;
        history->flags[i] = 0;
        history->active[i] = 0;
    }
}

extern "C" float projectCarOffset(DynamicsConductor *race, CarPhysics *car) {
    struct OffsetProjection {
        CoursePosition p;
        float x, y, z;
    } point;
    CarStateSub *state = &car->state;
    float length = *(float *)&car->params;
    point.x = state->position[0] + state->axes[0][0] * length;
    point.y = state->position[1] + state->axes[0][1] * length;
    point.z = state->position[2] + state->axes[0][2] * length;
    point.p.x = point.x;
    point.p.y = point.z;
    point.p.z = -point.y;
    point.p.hint = state->courseHint;
    return race->course->project(&point.p);
}

extern "C" float projectCarCenter(DynamicsConductor *race, CarPhysics *car) {
    CarStateSub *state = &car->state;
    CoursePosition p;
    p.x = state->position[0];
    p.y = state->position[2];
    p.z = -state->position[1];
    p.hint = state->courseHint;
    return race->course->project(&p);
}

extern "C" float raceCarDistance(DynamicsConductor *race, CarPhysics *car) {
    return projectCarCenter(race, car);
}

enum { ticksPerFrame = 3000 / raceFramesPerSecond };

// A jump of more than half the course is a crossing of the start line.
// Shift the saved pose by a lap to keep interpolation continuous across it.
extern "C" int checkPitProgress(DynamicsConductor *race, int index, float previous) {
    int backwards = 0;
    CarPhysics *car = race->carAt(index);
    CarStateSub *state = &race->carAt(index)->state;
    float length = race->courseLength();
    float current = state->progress;
    if (previous <= current) {
        if (previous + length * 0.5f < current) {
            backwards = 1;
            CarSavedPose *pose = &car->savedPose;
            pose->progress += length;
            if (++state->lapAdjustment > 250)
                state->lapAdjustment = 250;
        } else if (!state->lapAdjustment && state->f_434 && !state->isFinished) {
            float sector = race->sectorDistance(state->sectorIndex);
            if (previous < sector && sector <= current) {
                float fraction = (sector - previous) / (current - previous);
                unsigned ticks = race->elapsedTicks + (int)(fraction * ticksPerFrame);
                unsigned time = ticks / 3;
                unsigned elapsed = time - state->lapStartTime;
                if (!race->v05())
                    race->recordSector(index, state->f_434 - 1, state->sectorIndex, time, elapsed);
                race->crossSector(index, state->f_434, state->sectorIndex, ticks, time, elapsed);
                ++state->sectorIndex;
            }
            if (canDriveCar(car) && race->race->isPlayback) {
                float marker = race->markerDistance(state->markerIndex);
                if (previous < marker && marker <= current) {
                    float fraction = (marker - previous) / (current - previous);
                    int offset = (int)(fraction * ticksPerFrame);
                    unsigned ticks = race->elapsedTicks + offset;
                    unsigned elapsed = ticks / 3 - state->lapStartTime;
                    int record = race->drivingRecordIndex(car, 1);
                    postDrivingRecord(car, record, elapsed, race->race->isAutoDrive);
                    ++state->markerIndex;
                    int remaining = ticksPerFrame - offset;
                    record = race->drivingRecordIndex(car, 0);
                    if (race->race->isAutoDrive)
                        storeReplayViewFrame(car, record, fraction, remaining, marker, current);
                }
            }
            if (race->hasDistance1c()) {
                float marker = race->courseDistance1c();
                if (previous < marker && marker <= current) {
                    float fraction = (marker - previous) / (current - previous);
                    unsigned ticks = race->elapsedTicks + (int)(fraction * ticksPerFrame);
                    unsigned time = ticks / 3;
                    unsigned elapsed = time - state->lapStartTime;
                    int driving = canDriveCar(car);
                    int crossed = race->crossCourseMarker(index, state->f_434, ticks, time, elapsed);
                    if (driving && crossed && race->race->isPlayback) {
                        int record = race->drivingRecordIndex(car, 1);
                        postDrivingRecord(car, record, elapsed, race->race->isAutoDrive);
                    }
                }
            }
        }
    } else if (current + length * 0.5f < previous) {
        CarSavedPose *pose = &car->savedPose;
        pose->progress -= length;
        if (state->lapAdjustment) {
            --state->lapAdjustment;
        } else if (!state->isFinished) {
            // Indexes the sector just finished, then the lap's driving record.
            int timingIndex = state->sectorIndex;
            int lap = state->f_434;
            state->sectorIndex = 0;
            ++state->f_434;
            float distance = length - previous;
            float fraction = distance / (distance + current);
            int offset = (int)(fraction * ticksPerFrame);
            unsigned ticks = race->elapsedTicks + offset;
            unsigned time = ticks / 3;
            unsigned elapsed = time - state->lapStartTime;
            int remaining = ticksPerFrame - offset;
            if (!lap) {
                race->startLapTiming(index, time, remaining, fraction);
                if (canDriveCar(car) && !race->v06() && race->race->isAutoDrive)
                    storeReplayViewFrame(car, 0, fraction, remaining, 0.0f, current);
            } else {
                if (!race->v05())
                    race->recordSector(index, lap - 1, timingIndex, time, elapsed);
                int driving = canDriveCar(car);
                race->stepCar(index, (void *)lap, ticks, time, elapsed, (void *)remaining, fraction);
                if (driving && race->race->isPlayback) {
                    timingIndex = race->drivingRecordIndex(car, 1);
                    postDrivingRecord(car, timingIndex, elapsed, race->race->isAutoDrive);
                    if (race->v07() && !state->isFinished)
                        storeReplayViewFrame(car, timingIndex + 1, fraction, remaining, 0.0f, current);
                }
            }
            state->markerIndex = 0;
        }
    } else {
        backwards = 1;
    }
    return backwards;
}

void DynamicsConductor::updateCarProgress(int carIdx) {
    CarStateSub *sub = &carAt(carIdx)->state;
    float prevV = sub->progress;
    sub->progress = carProgress(carAt(carIdx));
    if (conductorCountdownFrames((unsigned int)this) > 0) {
        return;
    }
    if (checkPitProgress(this, carIdx, prevV) == 1) {
        sub->pitFlags |= 1;
        float speed = ee_sqrtf(sub->vx * sub->vx + sub->vy * sub->vy);
        if (speed > 5.0f / 3.6f) {
            if (!pitManager.slotAt(carIdx)->busy()) {
                unsigned char c = (unsigned char)sub->driverKind;
                if (c != 1 && c != 2) {
                    if (sub->pitState == 0) {
                        carAt(carIdx)->setPitMessage(1);
                    }
                }
            }
        } else if (speed < 3.0f / 3.6f) {
            carAt(carIdx)->setPitMessage(0);
        }
    } else {
        sub->pitFlags &= ~1;
        carAt(carIdx)->setPitMessage(0);
    }

    if (sub->pitState == 1 && sub->isFinished == 0) {
        if (sub->fullThrottleHold != 0) {
            carAt(carIdx)->setPitMessage(5);
        } else {
            carAt(carIdx)->setPitMessage(4);
        }
    }

    carAt(carIdx)->updatePitState(sub->progress, prevV);
}

extern "C" void advanceSectorHistory(DynamicsConductor *conductor) {
    for (int s = 0; s < conductor->sectorCount(); ++s) {
        if (conductor->prevSectorCounts[s] == conductor->sectorCounts[s])
            continue;
        for (int i = conductor->prevSectorCounts[s]; i < conductor->sectorCounts[s]; ++i) {
            int car = conductor->sectorCarIds[s][i];
            if (i == 0) {
                sectorLeaderHook(conductor, car);
                sectorUpdateHook(conductor, car);
            } else {
                unsigned int t = conductor->sectorTimes[s][i];
                sendFinishGap(conductor, car, t - conductor->sectorTimes[s][0]);
                sectorGapHook(conductor, car, t - conductor->sectorTimes[s][i - 1]);
                if (i == conductor->carCount - 1) {
                    sectorTailCarHook(conductor, car);
                } else {
                    sectorUpdateHook(conductor, car);
                }
                if (i == 1) {
                    sendSectorGap(conductor, conductor->sectorCarIds[s][0], conductor->sectorTimes[s][0] - t);
                }
            }
        }
        conductor->prevSectorCounts[s] = conductor->sectorCounts[s];
    }
}
