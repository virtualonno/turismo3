#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/dynamics_conductor_modes.h"
#include "core/race/race_event_queue.h"
#include "core/race/display_event.h"
#include "core/race/pit_events.h"

extern int carBestLapTime(unsigned);
extern int conductorFinishPhase(unsigned);
int recordBestGhost(DynamicsConductor *race, int car, unsigned time);
void setPitRequest(CarPhysics *car, int request);

extern "C" {
void ghostUpdateHook(void);
int updateGhostRun(DynamicsConductor *race);
float projectCarOffset(DynamicsConductor *race, CarPhysics *car);
void sendSectorNotice(DynamicsConductor *control, int index, int lap, int sector, unsigned, unsigned time, int invalid);
void sendLapNotice(DynamicsConductor *control, int index, int lap, unsigned, unsigned time, int invalid);
void sendSpeedNotice(DynamicsConductor *control, int index, float speed, int);
void applyTestOptions(DynamicsConductor *race, int index, int *a, int *b, int *mode, int *second);
}

float machineTestDistances[4] __attribute__((aligned(16))) = { 400.0f, 1000.0f, 6845.0f, -1.0f };

DynamicsConductorMachineTest::DynamicsConductorMachineTest() {}

unsigned long menuStubReturnZeroTwo(void) { return 0; }

extern "C" unsigned machineTestLapTime(DynamicsConductor *race, CarPhysics *car) {
    if (car->state.isFinished)
        return carBestLapTime((unsigned)car);
    return race->lapTime(car);
}

extern "C" int machineTestPhase(DynamicsConductor *race) {
    int phase = conductorFinishPhase((unsigned)race);
    if (phase >= 4)
        return 0;
    return phase;
}

extern "C" float machineTestDistance(DynamicsConductor *race, CarPhysics *car) {
    return projectCarOffset(race, car);
}

int machineTestStage(DynamicsConductor *race) {
    int stage = 1;
    switch (machineTestPhase(race)) {
    case 1: stage = 1; break;
    case 2: stage = 2; break;
    case 0:
    case 3: stage = 3; break;
    }
    return stage;
}

float machineTestDistance(DynamicsConductor *race) {
    return machineTestDistances[race->sectorCount() - 1];
}

float machineTestSectorEnd(DynamicsConductor *race, int index) {
    if (index >= race->sectorCount() - 1) index = 3;
    return machineTestDistances[index];
}

extern "C" void machineTestSectorNotice(DynamicsConductor *race, int car, int lap, int sector,
                                        unsigned, unsigned time, unsigned total) {
    RaceFreeRun *state = race->race;
    CarPhysics *vehicle = race->carAt(car);
    if (!state->raceOptionOne)
        sendSectorNotice(race, car, lap, sector, time, total, vehicle->state.lapInvalidFlags);
}

extern "C" void GT3_MACHINE_TEST_EMPTY_HOOK(void) {
}

extern "C" int finishMachineTest(DynamicsConductor *race, int index, int lap, int,
                                 unsigned time, unsigned total) {
    CarPhysics *car = race->carAt(index);
    CarStateSub *state = &car->state;
    RaceFreeRun *session = race->race;
    if (car->maxSpeed < car->speed) car->maxSpeed = car->speed;
    if (session->raceOptionOne) return 0;
    setPitRequest(car, 3);
    if (!state->isAiEntry && !race->isReplay) {
        switch (machineTestPhase(race)) {
        case 1:
        case 2:
            recordBestGhost(race, index, total);
            break;
        }
    }
    switch (machineTestPhase(race)) {
    case 1:
    case 2:
        sendLapNotice(race, index, lap, time, total, car->state.lapInvalidFlags);
        break;
    case 0:
    case 3:
        sendSpeedNotice(race, index, car->maxSpeed, car->state.lapInvalidFlags);
        break;
    }
    if (!index) PitRaceEvents::post(race->race, 5, 0, 2);
    return 1;
}

void advanceMachineTestGhost(DynamicsConductor *race) {
    ghostUpdateHook();
    int phase = machineTestPhase(race);
    if (phase >= 3) return;
    if (phase > 0) updateGhostRun(race);
}

extern "C" void machineTestOptions(DynamicsConductor *race, int index, int *a, int *b, int *c, int *d) {
    applyTestOptions(race, index, a, b, c, d);
}

extern "C" int machineTestOptionA(DynamicsConductor *race) {
    return 1;
}

int DynamicsConductorMachineTest::v05() {
    return 1;
}
