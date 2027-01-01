#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/dynamics_conductor_modes.h"
#include "core/race/race_event_queue.h"
#include "core/race/display_event.h"
#include "core/race/pit_events.h"

extern unsigned long conductorIsLinkedCourse(unsigned int param_0);
extern int carBestLapTime(unsigned);
int recordBestGhost(DynamicsConductor *race, int car, unsigned time);
void setPitRequest(CarPhysics *car, int request);

extern "C" {
void applyTestOptions(DynamicsConductor *race, int index, int *a, int *b, int *mode, int *second);
void checkCarContact(DynamicsConductor *, CarPhysics *car, int type, float scale);
void ghostUpdateHook(void);
int updateGhostRun(DynamicsConductor *race);
void sendSectorNotice(DynamicsConductor *control, int index, int lap, int sector, unsigned, unsigned time, int invalid);
void updateSectorDifference(DynamicsConductor *control, int index, int sector, unsigned time);
void sendLapNotice(DynamicsConductor *control, int index, int lap, unsigned, unsigned time, int invalid);
void updateLapDifference(DynamicsConductor *control, int index, unsigned time);
}

DynamicsConductorTimeTrial::DynamicsConductorTimeTrial() {}

extern "C" void timeTrialSetup(DynamicsConductor *race, int context) {
    race->DynamicsConductor::setup(context);
}

extern "C" void timeTrialStart(DynamicsConductor *race, int playback) {
    race->DynamicsConductor::start(playback);
}

extern "C" void timeTrialOptions(DynamicsConductor *race, int index, int *a, int *b, int *c, int *d) {
    applyTestOptions(race, index, a, b, c, d);
}

unsigned long timeTrialConductorInitFlag(void) {
    return 1;
}

extern "C" unsigned timeTrialLapTime(DynamicsConductor *race, CarPhysics *car) {
    if (car->state.isFinished)
        return carBestLapTime((unsigned)car);
    return race->timedLap(car);
}

void requestPitService(DynamicsConductor *race, CarPhysics *car, int) {
    RaceFreeRun *target = race->race;
    if (!target->raceOptionOne) {
        CarStateSub *state = &car->state;
        if (!state->isFinished) {
            if (!state->carIndex)
                PitRaceEvents::post(target, 10, state->carIndex);
            setPitRequest(car, 2);
        }
    }
}

extern "C" void timeTrialSectorNotice(DynamicsConductor *race, int car, int lap, int sector,
                                      unsigned, unsigned time, unsigned total) {
    CarPhysics *vehicle = race->carAt(car);
    updateSectorDifference(race, car, sector, total);
    sendSectorNotice(race, car, lap - 1, sector, time, total, ((unsigned char *)vehicle)[0x14a2]);
}

void finishPitService(DynamicsConductor *race, int index, unsigned time) {
    CarPhysics *car = race->carAt(index);
    CarStateSub *state = &car->state;
    if (!state->driverKind) {
        car->leavePit();
        PitRaceEvents::post(race->race, 4, index);
    }
    state->lapStartTime = time;
}

extern "C" void finishTimeTrialLap(DynamicsConductor *race, int index, int lap, int,
                                   unsigned time, unsigned total) {
    CarPhysics *car = race->carAt(index);
    CarStateSub *state = &car->state;
    RaceFreeRun *session = race->race;
    if (session->raceOptionOne) return;
    setPitRequest(car, 3);
    if (!state->isAiEntry) {
        if (!index) race->setReplayCountdown(3);
        PitRaceEvents::post(session, 5, index, 2);
        if (!race->isReplay) recordBestGhost(race, state->carIndex, total);
    }
    updateLapDifference(race, index, total);
    sendLapNotice(race, index, lap, time, total, car->state.lapInvalidFlags);
    state->lapStartTime = time;
}

void pollPitRequest(DynamicsConductor *race) {
    CarPhysics *car = race->carAt(0);
    unsigned flags = car->state.lapInvalidFlags;
    if (flags & 2) requestPitService(race, car, 0);
    else if (flags & 1) requestPitService(race, car, 1);
}

extern "C" void timeTrialV14(DynamicsConductor *race) {
    race->DynamicsConductor::v14();
}

extern "C" int timeTrialGhostUpdate(DynamicsConductor *race) {
    ghostUpdateHook();
    return updateGhostRun(race);
}

unsigned long timeTrialCourseRuleCode(unsigned int param_0) {
    unsigned long val_1;

    val_1 = conductorIsLinkedCourse((unsigned int)param_0);
    return val_1 != 0 ? 0 : 3;
}

unsigned long timeTrialConductorModeId(void) {
    return 2;
}

unsigned long timeTrialConductorRuleFlag(void) {
    return 1;
}

extern "C" int timeTrialModeAllowed(DynamicsConductor *race) {
    return !conductorIsLinkedCourse((unsigned int)race);
}

unsigned long menuStubReturnZeroFour(void) { return 0; }

extern "C" void timeTrialContact(DynamicsConductor *race, CarPhysics *car, int type, float scale) {
    checkCarContact(race, car, type, scale);
}

extern "C" void timeTrialLimits(DynamicsConductor *race, int index, int *a, int *b, int *c) {
    race->v26(index, a, b, c);
}

unsigned long timeTrialConductorGhostType(void) {
    return 2;
}

int DynamicsConductorTimeTrial::v05() {
    return 1;
}
