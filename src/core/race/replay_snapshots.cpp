#include <new>
#include "core/race/dynamics_conductor.h"
#include <string.h>
#include "core/race/replay_snapshots.h"
#include "core/race/race_event_queue.h"
#include "race_organization.h"
#include "core/system/unit_arena_64.h"

struct DrivingRecord {
    int flags, start, duration, reserved, value;
    char snapshotData[6912 - 20];
};

struct DrivingLog {
    char header[252];
    int current;
    char state[44];
    DrivingRecord *records;
};

extern "C" {

void saveCarSnapshot(DynamicsConductor *, ReplaySnapshot *, int);
void restoreGhostFrame(GhostEntry *entry, CarPhysics *car, int gear, float fraction);
void applyReplayFrame(DynamicsConductor *race, int index, const unsigned char *data);

}

int DynamicsConductor::markerCount() const {
    return reinterpret_cast<const RaceOrganization *>(race)->secondaryMarkerCount() + 1;
}

float DynamicsConductor::markerDistance(int index) const {
    return reinterpret_cast<const RaceOrganization *>(race)->secondaryMarkerDistance(index);
}

int canDriveCar(CarPhysics *car) {
    int result = 0;
    CarStateSub *state = &car->state;
    if (car->conductor->v05() && !state->pitState && !state->driverKind)
        result = 1;
    return result;
}

int DynamicsConductor::markerState(const CarPhysics *car) const {
    return car->state.markerIndex;
}

extern "C" {

void storeReplayViewFrame(CarPhysics *car, int index, float fraction, int flag, float, float) {
    GhostEntry *entry = (GhostEntry *)car->drivingRecord;
    DynamicsConductor *race = car->conductor;
    ReplaySnapshot *records = reinterpret_cast<ReplaySnapshot *>(reinterpret_cast<DrivingLog *>(entry)->records);
    ReplaySnapshot *record = &records[index];
    int frame = entry->recordData.buffer.frameCount;
    if (entry->recordData.initialized == 2 && index)
        frame -= records->frame;
    saveCarSnapshot(race, record, car->state.carIndex);
    record->flag = flag;
    record->frame = frame;
    record->fraction = fraction;
    unsigned ticks = race->elapsedTicks + raceTicksPerFrame;
    record->phase = ticks - ticks / 3 * 3;
}

}

void postDrivingRecord(CarPhysics *car, int index, int value, int save) {
    RaceEventQueue *queue = reinterpret_cast<RaceEventQueue *>(&reinterpret_cast<RaceFreeRun *>(car->raceSession)->events);
    queue->post(13, car->state.carIndex, 0);
    if (save) {
        DrivingLog *log = (DrivingLog *)car->drivingRecord;
        DrivingRecord *entry = &log->records[index];
        entry->duration = log->current - entry->start;
        entry->value = value;
    }
}

extern "C" {

void loadCarReplayFrame(CarPhysics *car, int index) {
    unsigned char *records = reinterpret_cast<unsigned char *>(reinterpret_cast<DrivingLog *>(car->drivingRecord)->records);
    applyReplayFrame(car->conductor, car->state.carIndex, records + index * 6912);
}

}

void setRaceReplayViewStateArg(void *data, int car, int index) {
    DynamicsConductor *race = (DynamicsConductor *)data;
    CarPhysics *vehicle = race->carAt(car);
    loadCarReplayFrame(vehicle, index);
    GhostEntry *entry = (GhostEntry *)vehicle->drivingRecord;
    ReplaySnapshot *records = reinterpret_cast<ReplaySnapshot *>(reinterpret_cast<DrivingLog *>(entry)->records);
    ReplaySnapshot *record = records + index;
    int frame = record->frame;
    if (entry->recordData.initialized == 2 && !index) frame = 0;
    entry->recordData.buffer.skip(frame, 0);
}

void setRaceReplayViewState(void *data, int car) {
    DynamicsConductor *race = (DynamicsConductor *)data;
    CarPhysics *vehicle = race->carAt(car);
    GhostEntry *entry = (GhostEntry *)vehicle->drivingRecord;
    if (!entry->activeFlag) {
        restoreGhostFrame(entry, vehicle, 1, 1.0f);
        storeReplayViewFrame(vehicle, 0, 1.0f, 0, 0.0f, vehicle->state.progress);
    }
}
