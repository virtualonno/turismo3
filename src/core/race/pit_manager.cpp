#include "core/race/dynamics_conductor.h"
#include <new>
#include "core/system/unit_arena_64.h"

void resolvePitContactPair(PitSlot *slot);
unsigned long long carIsInactive(unsigned);

extern "C" {
void bindContactBodies(PitSlot *slot, PitSlot *slots, int count);
void startContactMotion(PitSlot *slot, float scale);
void setPitSlotEnabled(PitSlot *slot, int enabled);
void updatePitSlot(PitSlot *slot);
void predictContactMotion(PitSlot *slot);
void advanceContactMotion(PitSlot *slot, float time);
void snapshotContactState(PitSlot *slot);
void updateContactImpact(PitSlot *slot, CarPhysics *car);

void configurePitSlotBody(PitSlot *slot, int index, RaceCourse *course, float axleFront, float axleRear,
                          float bodyWidth, float marginX, float marginY, float mass, float yawInertia,
                          CarPhysics *car);
int findPitContact(PitSlot *slot);
void stepContactSpin(PitSlot *slot, float time);
void finishPitMotion(PitSlot *slot);
void resolvePitWallHit(PitSlot *slot);
void resolvePitGroundHit(PitSlot *slot);

CarPhysics *lookupCar(DynamicsConductor **race, int index) {
    return (*race)->carAt(index);
}

void initPitSlot(PitManager *mgr, int index);
void bindPitSlots(PitManager *mgr);

#if GT3_EXTENDED_PHYSICS
void initPitManager(PitManager *mgr, DynamicsConductor *owner, RaceCourse *course) {
    mgr->course = course;
    mgr->owner = owner;
    mgr->count = owner->carCount;
    for (int i = 0; i < mgr->count; ++i) {
        initPitSlot(mgr, i);
    }
    bindPitSlots(mgr);
}

void resetPitSlot(PitManager *mgr, int index) {
    initPitSlot(mgr, index);
    bindPitSlots(mgr);
}

void initPitSlot(PitManager *mgr, int index) {
    PitSlot *slot = &mgr->slots[index];
    float axleFront = lookupCar(&mgr->owner, index)->params.axlePos[0];
    float axleRear = lookupCar(&mgr->owner, index)->params.axlePos[1];
    float bodyWidth = lookupCar(&mgr->owner, index)->params.bodyWidth;
    float marginX = lookupCar(&mgr->owner, index)->params.bodyWidth * 0.2f;
    float marginY = lookupCar(&mgr->owner, index)->params.bodyWidth * 0.2f;
    float mass = lookupCar(&mgr->owner, index)->params.mass;
    float yawInertia = lookupCar(&mgr->owner, index)->params.yawInertia;
    CarPhysics *car = lookupCar(&mgr->owner, index);
    configurePitSlotBody(slot, index, mgr->course, axleFront, axleRear, bodyWidth, marginX, marginY, mass,
                         yawInertia, car);
}

void bindPitSlots(PitManager *mgr) {
    mgr->count = mgr->owner->carCount;
    for (int i = 0; i < mgr->count; ++i) {
        bindContactBodies(&mgr->slots[i], mgr->slots, mgr->count);
    }
}
#else
void initPitManager(PitManager *mgr, DynamicsConductor *owner, RaceCourse *course) {
    mgr->course = course;
    mgr->owner = owner;
    mgr->count = owner->carCount;
    for (int i = 0; i < mgr->count; ++i) {
        PitSlot *slot = &mgr->slots[i];
        float axleFront = lookupCar(&mgr->owner, i)->params.axlePos[0];
        float axleRear = lookupCar(&mgr->owner, i)->params.axlePos[1];
        float bodyWidth = lookupCar(&mgr->owner, i)->params.bodyWidth;
        float marginX = lookupCar(&mgr->owner, i)->params.bodyWidth * 0.2f;
        float marginY = lookupCar(&mgr->owner, i)->params.bodyWidth * 0.2f;
        float mass = lookupCar(&mgr->owner, i)->params.mass;
        float yawInertia = lookupCar(&mgr->owner, i)->params.yawInertia;
        CarPhysics *car = lookupCar(&mgr->owner, i);
        configurePitSlotBody(slot, i, mgr->course, axleFront, axleRear, bodyWidth, marginX, marginY, mass,
                             yawInertia, car);
    }
    for (int i = 0; i < mgr->count; ++i) {
        bindContactBodies(&mgr->slots[i], mgr->slots, mgr->count);
    }
}
#endif
}

void PitManager::update() {
    enum { TrackHit = 0x200 };
    float elapsed = 1.0f;
    int i, j;
    for (i = 0; i < count; ++i) {
        startContactMotion(&slots[i], lookupCar(&owner, i)->distanceScale);
        setPitSlotEnabled(&slots[i], !carIsInactive((unsigned)lookupCar(&owner, i)));
    }
    int pass = 0;
    do {
        for (i = 0; i < count; ++i) {
            for (j = 0; j < count; ++j) {
                if (i != j) slots[i].separate(j);
            }
        }
        for (i = 0; i < count; ++i) updatePitSlot(&slots[i]);
        for (i = 0; i < count; ++i) predictContactMotion(&slots[i]);
        int hit = -1;
        float first = 2.0f;
        for (i = 0; i < count; ++i) {
            slots[i].resetMotion();
            if (findPitContact(&slots[i]) && slots[i].hitTime < first) {
                first = slots[i].hitTime;
                hit = i + TrackHit;
            }
            for (j = 0; j < count; ++j) {
                if (i != j) slots[i].detectCollision(j);
            }
            if (slots[i].hasCarHit && slots[i].hitTime < first) {
                first = slots[i].hitTime;
                hit = i;
            }
        }
        for (j = 0; j < count; ++j) slots[i].checkHeightLimit(first);
        if (hit < 0) break;
        elapsed = first;
        for (i = 0; i < count; ++i) advanceContactMotion(&slots[i], first);
        if (hit & TrackHit) {
            int car = hit & ~TrackHit;
            if (slots[car].hasWallHit) resolvePitWallHit(&slots[car]);
            else resolvePitGroundHit(&slots[car]);
        } else {
            resolvePitContactPair(&slots[hit]);
        }
        ++pass;
    } while (pass < 2);
    for (i = 0; i < count; ++i) {
        stepContactSpin(&slots[i], elapsed);
        finishPitMotion(&slots[i]);
        snapshotContactState(&slots[i]);
        updateContactImpact(&slots[i], lookupCar(&owner, i));
    }
}

extern "C" {
void advancePitContact(PitManager *mgr, int index) {
    PitSlot *slot = &mgr->slots[index];
    startContactMotion(slot, lookupCar(&mgr->owner, index)->distanceScale);
    setPitSlotEnabled(slot, 0);
    float lastTime = 1.0f;
    int step = 0;
    do {
        PitSlot *cur = &mgr->slots[index];
        updatePitSlot(cur);
        predictContactMotion(cur);
        cur->resetMotion();
        if (!findPitContact(cur)) {
            cur->checkHeightLimit(2.0f);
            break;
        }
        lastTime = mgr->slots[index].hitTime;
        cur->checkHeightLimit(lastTime);
        advanceContactMotion(cur, lastTime);
        if (mgr->slots[index].hasWallHit) {
            resolvePitWallHit(cur);
        } else {
            resolvePitGroundHit(cur);
        }
        step++;
    } while (step < 2);
    stepContactSpin(&mgr->slots[index], lastTime);
    finishPitMotion(&mgr->slots[index]);
    snapshotContactState(&mgr->slots[index]);
    updateContactImpact(&mgr->slots[index], lookupCar(&mgr->owner, index));
}
}
