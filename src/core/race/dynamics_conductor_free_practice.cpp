#include "gt3/compiler.h"
#include "gt3/edition.h"
#include <new>
#include "core/system/unit_arena_64.h"
#define GT3_EMIT_DISPLAY_EVENT_BASE_RTTI
#define GT3_EMIT_DISPLAY_DIFF_EVENTS_RTTI
#include "core/race/display_event.h"
#include "core/race/dynamics_conductor_modes.h"
#include <string.h>
#include "core/race/race_option_limits.h"
#include "core/race/timing_references.h"

unsigned int carBestLapTime(unsigned int car);

enum { noTime = 0x157529ff };

extern "C" {
void applyCarOptions(DynamicsConductor *race, int index, int *a, int *b, int *mode, int *second);
void sendSectorNotice(DynamicsConductor *control, int index, int lap, int sector, unsigned, unsigned time, int invalid);
void sendLapNotice(DynamicsConductor *control, int index, int lap, unsigned, unsigned time, int invalid);
}

DynamicsConductorFreePractice::DynamicsConductorFreePractice() {}

extern "C" void practiceOptions(DynamicsConductor *race, int index, int *a, int *b, int *c, int *d) {
    applyCarOptions(race, index, a, b, c, d);
}

extern "C" void practiceGrid(DynamicsConductor *, int index, int *mode, int *distance, int *speed) {
    if (!index) {
        *mode = 6;
        *distance = 0;
        *speed = 0;
    } else {
        *mode = 5;
        *distance = -(index * 200 + 300);
        *speed = 120;
    }
}

struct PracticeEntryTime {
    unsigned char pad00[4568];
    unsigned bestTime;
};

struct PracticeEntryGrid {
    unsigned char pad00[8];
    PracticeEntryTime **entries;
};

struct PracticeSessionGrid {
    unsigned char pad00[24];
    PracticeEntryGrid *grid;
};

extern "C" void startPracticeTimes(DynamicsConductor *race, int playback) {
    race->DynamicsConductor::start(playback);
    PracticeSessionGrid *state = reinterpret_cast<PracticeSessionGrid *>(race->race);
    for (int i = 0; i < race->carCount; ++i) {
        CarPhysics *vehicle = race->carAt(i);
        PracticeEntryGrid *grid = state->grid;
        PracticeEntryTime **entries = grid->entries;
        vehicle->improveTime(entries[i]->bestTime);
    }
}

unsigned long menuStubReturnZeroFive(void) { return 0; }

void timedSectorNotice(DynamicsConductor *control, int index, int lap, int sector,
                       unsigned, unsigned time, unsigned total) {
    RaceFreeRun *race = control->race;
    CarPhysics *car = control->carAt(index);
    int invalid = car->state.lapInvalidFlags;
    if (!invalid) {
        unsigned best = ((TimingReferences *)race)->sectors[sector];
        if (best != noTime) {
            RaceDisplayTimeDiffEvent event;
            event.difference = total - best;
            event.carIndex = index;
            event.send(race);
            invalid = car->state.lapInvalidFlags;
        }
    }
    sendSectorNotice(control, index, lap, sector, time, total, invalid);
}

void notifyPitService(DynamicsConductor *race, int index, unsigned time) {
    CarStateSub *state = &race->carAt(index)->state;
    if (!index) {
        RaceFreeRun *target = race->race;
        RaceDisplayInformationEvent event;
        event.carIndex = index;
        event.code = 3;
        event.send(target);
    }
    state->lapStartTime = time;
}

void timedLapNotice(DynamicsConductor *control, int index, int lap, unsigned,
                    unsigned start, unsigned time) {
    RaceFreeRun *race = control->race;
    CarPhysics *car = control->carAt(index);
    CarStateSub *state = &car->state;
    int invalid = car->state.lapInvalidFlags;
    if (!invalid) {
        unsigned best = ((TimingReferences *)race)->lap;
        if (best != noTime) {
            RaceDisplayTimeDiffEvent event;
            event.difference = time - best;
            event.carIndex = index;
            event.send(race);
        }
        if (time < best) {
            RaceDisplayInformationEvent event;
            event.code = 2;
            event.carIndex = index;
            event.send(race);
        }
        invalid = car->state.lapInvalidFlags;
    }
    sendLapNotice(control, index, lap, start, time, invalid);
    car->clearFrameFlags();
    state->lapStartTime = start;
}

void orderGridCars(DynamicsConductor *race) {
    int i;
    for (i = 7; i >= 0; --i) race->raceOrder[i] = -1;
    for (i = 0; i < race->carCount; ++i) {
        int position = gridOptions(race, i)->position;
        race->carAt(i)->state.racePosition = position + 1;
        race->raceOrder[position] = i;
    }
}

void sortRaceOrderByTime(DynamicsConductor *race) {
    int i;
    for (i = 1; i < race->carCount; ++i) {
        int index = race->raceOrder[i];
        int j = i - 1;
        while (j >= 0) {
            unsigned int a = carBestLapTime((unsigned int)race->carAt(race->raceOrder[j]));
            unsigned int b = carBestLapTime((unsigned int)race->carAt(index));
            if (b >= a) {
                break;
            }
            race->raceOrder[j + 1] = race->raceOrder[j];
            --j;
        }
        race->raceOrder[j + 1] = index;
    }
    for (i = 0; i < race->carCount; ++i) {
        race->carAt(race->raceOrder[i])->state.racePosition = i + 1;
    }
}

int DynamicsConductorFreePractice::v35() {
    return 0;
}

extern "C" void menuEmptyHookThree(void) {
}

ee_u64 freePracticeConductorFlagB(void) {
    return 1;
}

extern "C" void practiceUpdatePits(DynamicsConductor *race) {
    race->updatePits();
}

ee_u64 freePracticeConductorFlagC(void) {
    return 0;
}

ee_u64 freePracticeConductorFlagD(void) {
    return 1;
}

extern "C" unsigned practiceTimedLap(DynamicsConductor *race, CarPhysics *car) {
    return race->timedLap(car);
}

int menuStubReturnThreeTwo(void) { return 3; }
