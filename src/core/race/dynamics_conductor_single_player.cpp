#include "gt3/compiler.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_display_event_types.h"
#include "core/race/dynamics_conductor_modes.h"
#include "core/race/race_event_queue.h"

extern int conductorIsLinkedCourse(unsigned);

extern "C" {
void advanceSectorHistory(DynamicsConductor *conductor);
void applyCarOptions(DynamicsConductor *race, int index, int *a, int *b, int *mode, int *second);
}

struct RaceStartModeView {
    unsigned char header[84];
    int startMode;
};

DynamicsConductorSinglePlayer::DynamicsConductorSinglePlayer() {
    limits = singlePlayerLimits;
}

void queryPitLapLimit(DynamicsConductor *race, int index, int *kind, int *limit, int *laps) {
    if (reinterpret_cast<const RaceStartModeView *>(race->race)->startMode == 3) {
        if (!index) *kind = 8;
        *laps = 80;
        return;
    }
    race->queryLapLimit(index, kind, limit, laps);
}

void tickPitCountdown(DynamicsConductor *race) {
    RaceFreeRun *session = race->race;
    if (reinterpret_cast<const RaceStartModeView *>(session)->startMode == 3) {
        CarPhysics *car = race->carAt(0);
        int ready;
        if (car->countdown <= 0) ready = 0;
        else ready = --car->countdown == 0;
        if (ready) {
            car->leavePit();
            ((RaceEventQueue *)&session->events)->post(4, 0, 0);
        }
    }
}

extern "C" void GT3_SINGLE_PLAYER_START_HOOK(void) {
}

extern "C" int singlePlayerModeAllowed(DynamicsConductor *race) {
    int linked = conductorIsLinkedCourse((unsigned)race);
    if (linked == 0) {
        return 0;
    } else if (linked > 0) {
        return 0;
    } else {
        return 0;
    }
}

extern "C" void GT3_SINGLE_PLAYER_CONTACT_HOOK(void) {
}

void DynamicsConductorSinglePlayer::v01() {
    advanceSectorHistory(this);
}

extern "C" void singlePlayerRecordSector(DynamicsConductor *race, int car, int lap, int sector, unsigned time) {
    race->recordSectorTime(car, lap, sector, time);
}

extern "C" void singlePlayerUpdatePits(DynamicsConductor *race) {
    race->updatePits();
}

ee_u64 singlePlayerFinishFlag(unsigned int conductor) {
    return reinterpret_cast<const DynamicsConductor *>(conductor)->limits.battleFinishFlag;
}

ee_u64 singlePlayerModeFlagA(void) {
    return 1;
}

ee_u64 singlePlayerModeFlagB(void) {
    return 1;
}

extern "C" void singlePlayerOptions(DynamicsConductor *race, int index, int *a, int *b, int *c, int *d) {
    applyCarOptions(race, index, a, b, c, d);
}
