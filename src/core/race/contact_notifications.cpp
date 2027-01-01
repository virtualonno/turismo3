#include <new>
#include "core/race/dynamics_conductor.h"
#include "core/system/unit_arena_64.h"

struct CourseLineAccessor;
int isInMainRunLineRange(CourseLineAccessor *self, float dist, int margin);

unsigned long conductorBattleNoOpponent(void) {
    return 0;
}

unsigned long conductorBattleNoPosition(void) {
    return 0;
}

unsigned long conductorBattleNoContact(void) {
    return 0;
}

unsigned long conductorBattleNoTarget(void) {
    return 0;
}

unsigned long conductorBattleReturnOne(void) {
    return 1;
}

int checkCarMode(CarPhysics *car) {
    if (car->state.driverKind) return 0;
    return car->conductor->v35();
}

extern "C" void updateTrackLimits(DynamicsConductor *race, CarPhysics *car, int flagged, int offTrack) {
    CarStateSub *state = &car->state;
    if (state->lapInvalidFlags || state->driverKind)
        return;
    int penalty = 0;
    if (flagged == 4 && isInMainRunLineRange(reinterpret_cast<CourseLineAccessor *>(&race->pitLane),
                                              state->progress, 0)) {
        int result = race->v37();
        if (result > penalty)
            penalty = result;
    }
    if (offTrack == 4) {
        int result = race->v38();
        if (result > penalty)
            penalty = result;
    }
    switch (penalty) {
    case 2:
        state->offTrackFrames = 255;
        break;
    case 1:
        ++state->offTrackFrames;
        break;
    default:
        state->offTrackFrames = 0;
        break;
    }
    if (state->offTrackFrames)
        state->lapInvalidFlags = 2;
}

extern "C" void menuEmptyStubA(void) {
}

extern "C" void checkCarContact(DynamicsConductor *, CarPhysics *car, int type, float scale) {
    CarStateSub *state = &car->state;
    if (state->carIndex || state->isFinished) return;
    int flagged = 0;
    switch (type) {
    case 0:
        scale *= ((float *)car)[23];
        if (scale > 10.0f) flagged = 1;
        break;
    case 1: break;
    case 2: flagged = 1; break;
    }
    if (flagged) state->lapInvalidFlags |= 1;
}
