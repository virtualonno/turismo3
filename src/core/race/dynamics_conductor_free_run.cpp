#include "gt3/compiler.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/race_event_queue.h"
#include "core/race/display_event.h"
#include "core/race/replay_snapshots.h"
#include "core/race/pit_events.h"

void postRaceEvent(RaceEvents *, int type, int value, int lifetime) __asm__("post__14RaceEventQueueiii");

static inline bool isFasterTime(unsigned int lapTime, GhostRecordSlot *rec) {
    if (lapTime < rec->header()->bestTime) {
        return true;
    }
    return false;
}

void resetActiveGhost(GhostEntry *entry);
unsigned long resetGhostRecordSlot(unsigned);
void updateReplayCars(DynamicsConductor *race, int skipFirst);
extern "C" void applyReplayFrame(DynamicsConductor *race, int index, const unsigned char *data);

extern "C" {
void applyTestOptions(DynamicsConductor *race, int index, int *a, int *b, int *mode, int *second);
void updateSectorDifference(DynamicsConductor *control, int index, int sector, unsigned time);
void sendSectorNotice(DynamicsConductor *control, int index, int lap, int sector, unsigned, unsigned time, int invalid);
void updateLapDifference(DynamicsConductor *control, int index, unsigned time);
void sendLapNotice(DynamicsConductor *control, int index, int lap, unsigned, unsigned time, int invalid);
void saveCarSnapshot(DynamicsConductor *, ReplaySnapshot *, int);
}

DynamicsConductorFreeRun::DynamicsConductorFreeRun() {}

void DynamicsConductorFreeRun::setup(int context) {
    DynamicsConductor::setup(context);
}

void DynamicsConductorFreeRun::start(int playback) {
    DynamicsConductor::start(playback);
    if (!isReplay) {
        GhostRecordHeader *header = race->ghostManager->getEntry(256)->bestRecord->header();
        if (!header->bestTime) {
            header->bestTime = 359999999;
        }
    }
}

void DynamicsConductorFreeRun::carOptions(int index, int *a, int *b, int *c, int *d) {
    applyTestOptions(this, index, a, b, c, d);
    if (*d) {
        *d = 2;
    }
}

int DynamicsConductorFreeRun::v30() { return 0; }

extern "C" void freeRunSectorNotice(DynamicsConductor *race, int car, int lap, int sector,
                                    unsigned, unsigned time, unsigned total) {
    CarPhysics *vehicle = race->carAt(car);
    updateSectorDifference(race, car, sector, total);
    sendSectorNotice(race, car, lap - 1, sector, time, total, ((unsigned char *)vehicle)[0x14a2]);
}

extern "C" void saveActiveGhostFrame(GhostEntry *entry, CarPhysics *car, float fraction, int flag) {
    ReplaySnapshot *record = (ReplaySnapshot *)entry->activeRecord->header();
    DynamicsConductor *race = car->conductor;
    saveCarSnapshot(race, record, car->state.carIndex);
    record->flag = flag;
    record->fraction = fraction;
    unsigned ticks = race->elapsedTicks + raceTicksPerFrame;
    record->phase = ticks - ticks / 3 * 3;
    resetActiveGhost(entry);
}

extern "C" void restoreGhostFrame(GhostEntry *entry, CarPhysics *car, int gear, float fraction) {
    if (!entry->activeFlag) {
        GhostRecordSlot *slot = &entry->recordData;
        ReplaySnapshot *record = (ReplaySnapshot *)slot->header();
        DynamicsConductor *race = car->conductor;
        CarStateSub *state = &car->state;
        applyReplayFrame(race, state->carIndex, (const unsigned char *)record);
        state->f_434 = gear;
        resetGhostRecordSlot((unsigned)slot);
        fraction -= record->fraction;
        if (fraction < 0.0f) {
            if (!race->race->isPlayback && state->carIndex == 1) updateReplayCars(race, 1);
            fraction += 1.0f;
        }
        car->timeOffset = fraction;
    }
}

void DynamicsConductorFreeRun::updateGhost(GhostEntry *entry, void *input) {
    if (entry->enabled) {
        race->ghostManager->getEntry(256)->update(input);
    }
}

extern "C" void startFreeRunLap(DynamicsConductor *race, int index, unsigned time, int flag, float fraction) {
    CarPhysics *car = race->carAt(index);
    CarStateSub *state = &car->state;
    RaceFreeRun *session = race->race;
    if (!index) {
        GhostManager *manager = session->ghostManager;
        if (state->pitState) {
            car->leavePit();
            car->countdown = 0;
            PitRaceEvents::post(session, 4, 0, 0);
        }
        if (!session->isPlayback && race->carCount == 2) {
            GhostEntry *entry = manager->getEntry(1);
            restoreGhostFrame(entry, race->carAt(1), 0, fraction);
        }
        if (!race->isReplay) {
            GhostEntry *entry = manager->getEntry(256);
            saveActiveGhostFrame(entry, car, fraction, flag);
        }
    }
    if (state->isAiEntry || race->race->isAutoDrive) car->preparePit();
    state->lapStartTime = time;
}

void DynamicsConductorFreeRun::stepCar(int carIndex, void *input, int ticks, unsigned int frame, unsigned int time, void *record, float dt) {
    CarPhysics *car = carAt(carIndex);
    CarStateSub *sub = &car->state;

    updateLapDifference(this, carIndex, time);
    sendLapNotice(this, carIndex, (int)input, frame, time, car->state.lapInvalidFlags);

    RaceFreeRun *r = this->race;
    if (carIndex == 0) {
        GhostManager *mgr = r->ghostManager;
        GhostEntry *entry = mgr->getEntry(256);

        if (!this->isReplay) {
#if GT3_EXTENDED_PHYSICS
            bool canSave = false;
            if (!entry->invalid()) {
                canSave = true;
            }
            entry->finish();
#else
            entry->finish();
            bool canSave;
            if (entry->recordData.buffer.invalid) {
                canSave = false;
            } else {
                canSave = true;
            }
#endif
            GhostRecordSlot *active = entry->activeRecord;
            int maxFrames = 36000;
            if (active->buffer.frameCount >= maxFrames) {
                canSave = false;
            }
            if (canSave) {
                active->header()->bestTime = time;
                if (isFasterTime(time, entry->bestRecord)) {
                    entry->saveBest();
                    RaceGhostFlags *flags = &r->ghostFlags;
                    flags->finished = 1;
                    bool better;
                    if (mgr->getEntry(1)->activeFlag != 0) {
                        better = true;
                    } else {
                        better = isFasterTime(time, &mgr->getEntry(1)->recordData);
                    }
                    if (better) {
                        flags->laps = 1;
                        r->onGhostRecord(1, 1);
                    }
                }
            }
        }

        if (r->isPlayback == 0 && this->carCount == 2) {
            GhostEntry *ghostEntry = mgr->getEntry(1);
            CarPhysics *ghostCar = carAt(1);
            restoreGhostFrame(ghostEntry, ghostCar, (int)input, dt);
        }

        if (!this->isReplay) {
            GhostEntry *playerEntry = mgr->getEntry(256);
            saveActiveGhostFrame(playerEntry, car, dt, (int)record);
        }
    }

    if (sub->isAiEntry != 0 || this->race->isAutoDrive != 0) {
        car->preparePit();
    }
    car->clearFrameFlags();
    sub->lapStartTime = frame;
}

void DynamicsConductorFreeRun::tickCountdown() {
    CarPhysics *car = carAt(0);
    bool expired;
    if (car->countdown <= 0) {
        expired = false;
    } else {
        expired = --car->countdown == 0;
    }
    if (expired) {
        car->leavePit();
        postRaceEvent(&race->events, 4, 0, 0);
    }
}

void DynamicsConductorFreeRun::v14() { DynamicsConductor::v14(); }

int DynamicsConductorFreeRun::v35() { return 0; }

int DynamicsConductorFreeRun::v36() { return 0; }

int DynamicsConductorFreeRun::v37() { return 0; }

int DynamicsConductorFreeRun::v38() { return 0; }

int DynamicsConductorFreeRun::v39() { return 0; }

int DynamicsConductorFreeRun::v29(CarPhysics *car) { return timedLap(car); }

extern "C" void freeRunLimits(DynamicsConductor *race, int index, int *a, int *b, int *c) {
    race->v26(index, a, b, c);
}

int DynamicsConductorFreeRun::unlimitedLaps() { return 2; }

int DynamicsConductorFreeRun::v05() { return 1; }
