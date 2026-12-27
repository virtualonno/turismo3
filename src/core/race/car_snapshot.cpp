#include "core/race/dynamics_conductor.h"
#include "core/race/replay_events.h"
#include <new>
#include "core/system/unit_arena_64.h"

int pitContactStateSize(PitSlot *slot);

struct CarReplaySnapshot {
    unsigned char f_00;
    unsigned char f_01;
    unsigned char f_02;
    unsigned char pad03[36 - 3];
    CarReplayImage image;
    unsigned char contacts[1024];
};

void copyCarReplay(CarReplayImage *image, const CarPhysics *car);
void restoreCarReplay(CarPhysics *car, const CarReplayImage *image);

extern "C" {
void *memset(void *dst, int value, unsigned int size);
void *saveContactState(PitSlot *slot, void *buffer);
void *restoreContactState(PitSlot *slot, void *buffer);
void resetPitSlot(PitManager *mgr, int index);
}

extern "C" void saveCarSnapshot(DynamicsConductor *conductor, CarReplaySnapshot *snapshot, int carIndex) {
    CarPhysics *car = conductor->carAt(carIndex);
    copyCarReplay(&snapshot->image, car);
    memset(snapshot->contacts, 0, sizeof(snapshot->contacts));
    PitSlot *slot = conductor->pitManager.slotAt(carIndex);
    if ((unsigned int)pitContactStateSize(slot) <= sizeof(snapshot->contacts)) {
        saveContactState(slot, snapshot->contacts);
    }
}

extern "C" void applyReplayFrame(DynamicsConductor *race, int index, const unsigned char *data) {
    const CarReplaySnapshot *snapshot = (const CarReplaySnapshot *)data;
    CarPhysics *car = race->carAt(index);
    CarStateSub *state = &car->state;
    unsigned char active = state->isAiEntry;
    unsigned char carIndex = state->carIndex;
    signed char mode = state->driverKind;
    restoreCarReplay(car, &snapshot->image);
    state->isAiEntry = active;
    state->carIndex = carIndex;
    state->driverKind = mode;
    state->lapStartTime = (unsigned)(race->elapsedTicks + snapshot->f_02) / 3;
    PitManager *manager = &race->pitManager;
#if GT3_EXTENDED_PHYSICS
    resetPitSlot(manager, index);
#endif
    int sum = 0;
    for (unsigned i = 0; i < sizeof(snapshot->contacts); ++i) sum += snapshot->contacts[i];
    if (sum)
        restoreContactState(&manager->slots[index], (void *)snapshot->contacts);
}
