#include "core/race/dynamics_conductor.h"
#include <new>
#include "core/system/unit_arena_64.h"

extern "C" void preparePitSlots(DynamicsConductor *race) {
    for (int i = 0; i < race->carCount; ++i) {
        CarStateSub *state = &race->carAt(i)->state;
        PitManager *manager = &race->pitManager;
        char *slot = (char *)manager + i * sizeof(PitSlot);
        slot += (char *)manager->slots - (char *)manager;
        PitMotion *motion = &((PitSlot *)slot)->motionSnapshot;
        int hint = state->courseHint;
        for (int j = 0; j < 3; ++j) {
            motion->position[j] = state->position[j];
            motion->velocity[j] = state->velocity[j];
        }
        motion->heading = state->angles[headingAxis];
        motion->yawRate = state->yawRate;
        motion->hint = hint;
    }
}

extern "C" void commitPitSlots(DynamicsConductor *race) {
    for (int i = 0; i < race->carCount; ++i) {
        CarStateSub *state = &race->carAt(i)->state;
        PitManager *manager = &race->pitManager;
        char *slot = (char *)manager + i * sizeof(PitSlot);
        slot += (char *)manager->slots - (char *)manager;
        PitMotion *motion = &((PitSlot *)slot)->motionSnapshot;
        for (int j = 0; j < 3; ++j) {
            state->position[j] = motion->position[j];
            state->velocity[j] = motion->velocity[j];
        }
        state->angles[headingAxis] = motion->heading;
        state->yawRate = motion->yawRate;
    }
}
