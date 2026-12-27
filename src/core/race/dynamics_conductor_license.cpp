#include "gt3/compiler.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/dynamics_conductor_modes.h"
#include <string.h>
#include "core/race/race_event_queue.h"
#include "core/race/display_event.h"
#include "core/race/dynamics_updates.h"
#include "core/race/pit_events.h"

extern int carBestLapTime(unsigned);
extern int conductorIsLinkedCourse(unsigned);
extern unsigned long long conductorFinishPhase(unsigned);
struct LicenseFlags { unsigned char active, option, mode; };
extern "C" int queryCombinedLimits(DynamicsConductor *race, int, int *kind, int *limit, int *laps);

extern "C" {
void ghostUpdateHook(void);
int updateGhostRun(DynamicsConductor *race);
void applyTestOptions(DynamicsConductor *race, int index, int *a, int *b, int *mode, int *second);
void checkCarContact(DynamicsConductor *, CarPhysics *car, int type, float scale);
void sendSectorNotice(DynamicsConductor *control, int index, int lap, int sector, unsigned, unsigned time, int invalid);
void updateLicenseCar(DynamicsConductor *race, CarPhysics *car);
}

DynamicsConductorLicense::DynamicsConductorLicense() {}

extern "C" void initializeLicenseGrid(DynamicsConductor *race, int replayMode) {
    race->initialize(replayMode);
    RaceStartInfo *info = (RaceStartInfo *)race->race;
    info->position = -2;
    info->limit = 0x157529ff;
}

extern "C" int licenseGhostUpdate(DynamicsConductor *race) {
    ghostUpdateHook();
    return updateGhostRun(race);
}

extern "C" unsigned long long licenseLimit(DynamicsConductor *race) {
    return conductorFinishPhase((unsigned)race);
}

int raceLimitsIsReleased(unsigned int param_0) {
    return *(unsigned char *)(unsigned char *)(unsigned int)param_0 != 0;
}

extern "C" int licenseInactive(const unsigned char *race) {
    const LicenseFlags *flags = (const LicenseFlags *)(race + 0xe340);
    return !flags->active;
}

extern "C" int licenseAlternateMode(const unsigned char *race) {
    const LicenseFlags *flags = (const LicenseFlags *)(race + 0xe340);
    if (flags->mode != 3)
        return 0;
    return flags->option != 1;
}

int raceMarkerIndex(DynamicsConductor *race, CarPhysics *car, int previous) {
    if (!race->v07()) {
        typedef int (DynamicsConductor::*MarkerQuery)(const CarPhysics *, int) const;
        return (race->*(MarkerQuery)&DynamicsConductor::markerState)(car, previous);
    }
    int lap = car->state.f_434;
    int marker = (lap - 1) * race->markerCount() + car->state.markerIndex;
    if (previous) --marker;
    return marker;
}

unsigned licenseLapTime(DynamicsConductor *race, CarPhysics *car) {
    if (car->state.isFinished)
        return carBestLapTime((unsigned)car);
    if (!raceLimitsIsReleased((unsigned)&race->limits))
        return race->lapTime(car);
    return race->timedLap(car);
}

void queryRaceRestrictions(DynamicsConductor *race, int index, int *kind, int *limit, int *laps) {
    if (!queryCombinedLimits(race, index, kind, limit, laps)) {
        // The shared limit dispatch passes the lap output even to the shorter query.
        typedef int (DynamicsConductor::*LimitQuery)(int, int *, int *, int *);
        (race->*(LimitQuery)&DynamicsConductor::queryLimit3a)(index, kind, limit, laps);
        race->queryLapLimit(index, kind, limit, laps);
    }
}

extern "C" void licenseSectorNotice(DynamicsConductor *race, int car, int lap, int sector,
                                    unsigned, unsigned time, unsigned total) {
    CarPhysics *vehicle = race->carAt(car);
    int index = (lap - 1) * race->sectorCount() + sector;
    sendSectorNotice(race, car, 1, index, time, total, ((unsigned char *)vehicle)[0x14a2]);
}

void finishLicensePitService(DynamicsConductor *race, int index, unsigned time) {
    CarPhysics *car = race->carAt(index);
    CarStateSub *state = &car->state;
    int release = raceLimitsIsReleased((unsigned)&race->limits);
    if (release) {
        state->lapStartTime = time;
        car->leavePit();
        if (!index) PitRaceEvents::post(race->race, 4, 0);
    }
}

extern "C" void finishLicenseSector(DynamicsConductor *race, int car, int lap, int, unsigned time, unsigned total) {
    CarPhysics *vehicle = race->carAt(car);
    if (race->limits.mode() == 3 && race->v30() == lap) {
        race->onLicenseCarFinish(vehicle, total);
    } else {
        int last = lap * race->sectorCount() - 1;
        sendSectorNotice(race, car, lap, last, time, total, vehicle->state.lapInvalidFlags);
    }
}

extern "C" int finishLicenseLap(DynamicsConductor *race, int car, int, int, unsigned, unsigned time) {
    if (race->limits.mode() == 2) {
        race->onLicenseCarFinish(race->carAt(car), time);
        return 1;
    }
    return 0;
}

extern "C" void menuEmptyHookTwo(void) {
}

extern "C" void stepLicenseCars(DynamicsConductor *race) {
    for (int i = 0; i < race->carCount; ++i)
        updateLicenseCar(race, race->carAt(i));
    race->DynamicsConductor::v14();
}

int menuStubReturnThreeOne(void) { return 3; }

ee_u64 licenseConductorModeId(void) {
    return 2;
}

ee_u64 licenseConductorRuleFlag(void) {
    return 1;
}

extern "C" int licenseModeAllowed(DynamicsConductor *race) {
    return !conductorIsLinkedCourse((unsigned)race);
}

unsigned long menuStubReturnZeroThree(void) { return 0; }

extern "C" void licenseContact(DynamicsConductor *race, CarPhysics *car, int type, float scale) {
    checkCarContact(race, car, type, scale);
}

extern "C" void licenseOptions(DynamicsConductor *race, int index, int *a, int *b, int *c, int *d) {
    applyTestOptions(race, index, a, b, c, d);
}

int DynamicsConductorLicense::v05() {
    return 1;
}
