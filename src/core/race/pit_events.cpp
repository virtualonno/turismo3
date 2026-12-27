#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_event_queue.h"
#define GT3_EMIT_DISPLAY_EVENT_BASE_RTTI
#define GT3_EMIT_DISPLAY_DIFF_EVENTS_RTTI
#include "core/race/display_event.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/pit_events.h"

void initWheelWear(CarPhysics *car);
int reachedRaceLimit(CarPhysics *car);
void setPitRequest(CarPhysics *car, int request);
int pitSlotEntryIndex(unsigned int slot);

void DynamicsConductor::onPitEntry(int index) {
    RaceFreeRun *target = race;
    RaceDisplayInformationEvent event;
    event.carIndex = index;
    event.code = 1;
    event.send(target);
}

void DynamicsConductor::onPitExit(int index) {
    RaceFreeRun *target = race;
    RaceDisplayInformationEvent event;
    event.carIndex = index;
    event.code = 6;
    event.send(target);
}

int CarPhysics::inPitLane() {
    CarStateSub *s = &state;
    DynamicsConductor *cond = conductor;
    if (s->pitState >= 2 && s->pitState <= 4) {
        float length = cond->courseLength();
        float progress = s->progress;
        if (progress < length * 0.5f) {
            progress += length;
        }
        if (progress < cond->pitPointDistance(1)) {
            return 0;
        }
        if (!(cond->pitPointDistance(-1) < progress)) {
            return 1;
        }
    }
    return 0;
}

// Advances pit-lane entry, box service, and pit-exit transitions using course
// distances wrapped across the start/finish line; speed thresholds convert km/h to m/s.
void CarPhysics::updatePitState(float curV, float prevV) {
    CarStateSub *sub = &state;
    DynamicsConductor *cond = this->conductor;
    if (!cond->hasPits()) {
        return;
    }

    float courseLen = cond->courseLength();
    float halfLen = courseLen * 0.5f;
    if (curV < halfLen) {
        curV += courseLen;
    }
    if (prevV < halfLen) {
        prevV += courseLen;
    }

    if (sub->pitTimer != 0) {
        setPitMessage(11);
    }

    if (sub->pitFlags & 1) {
        unsigned char c = (unsigned char)sub->driverKind;
        if (c == 1 || c == 2) {
            return;
        }
        if (sub->pitState != 0 || !(sub->pitFlags & 0x10)) {
            return;
        }
        if (!(curV > cond->pitPointDistance(3))) {
            return;
        }
        if (!(curV < cond->pitPointDistance(-2))) {
            return;
        }
        float p3 = cond->pitPointDistance(-3);
        if (prevV > p3 && curV <= p3) {
            exitPitBox();
            setPitMessage(12);
            return;
        }
        if (sub->vx > 5.0f / 3.6f || sub->vx < -5.0f / 3.6f ||
            sub->vy > 5.0f / 3.6f || sub->vy < -5.0f / 3.6f) {
            if (!conductor->pitManager.slotAt(sub->carIndex)->busy()) {
                setPitMessage(2);
            }
        }
        return;
    }

    int needService = 0;
    DynamicsConductor *cond2 = this->conductor;
    for (int i = 0; i < 4; i++) {
        if (state.wheels[i].tireWear != cond2->freshTire.wear) {
            needService |= 1;
        }
        if (state.wheels[i].needRepair != 0) {
            needService |= 2;
        }
    }
    if (cond2->requiresService()) {
        needService |= 4;
    }

    int atLimit = reachedRaceLimit(this);
    switch (sub->pitState) {
    case 2: {
        float p1 = cond->pitPointDistance(1);
        if (curV >= p1 && p1 < courseLen && !(sub->pitFlags & 0x10)) {
            leavePit();
            setPitMessage(0);
            return;
        }
        if (prevV < p1 && p1 <= curV) {
            cond->onPitEntry(sub->carIndex);
        }
        float boxV = cond->pitBoxDistance(sub->pitBoxId) - 25.0f;
        if (prevV < boxV && boxV <= curV) {
            if (atLimit) {
                exitPitBox();
                setPitMessage(8);
            } else if (needService == 0) {
                exitPitBox();
                setPitMessage(9);
            } else if (sub->vx >= 100.0f / 3.6f) {
                exitPitBox();
                setPitMessage(7);
            } else {
                approachPitBox();
            }
        } else {
            setPitMessage(10);
        }
        break;
    }
    case 3: {
        if (sub->pitTimer == 0) {
            float boxV = cond->pitBoxDistance(sub->pitBoxId);
            if (needService != 0 && prevV < boxV && boxV <= curV) {
                resetState();
                sub->pitTimer = 5 * raceFramesPerSecond;
                setPitMessage(11);
            } else if (boxV + 0.5f <= curV) {
                exitPitBox();
                sub->pitFlags &= ~0x04;
            }
        } else if (sub->pitTimer == raceFramesPerSecond) {
            initWheelWear(this);
        }
        break;
    }
    case 4: {
        float p1 = cond->pitPointDistance(1);
        if (curV >= p1 && curV < courseLen && !(sub->pitFlags & 0x10)) {
            leavePit();
            setPitMessage(0);
        }
        float exitV, checkV;
        if (sub->driverKind != 0 || sub->isFinished != 0) {
            exitV = cond->pitPointDistance(-1);
            checkV = cond->pitPointDistance(-2);
        } else {
            exitV = cond->pitPointDistance(-2);
            checkV = cond->pitPointDistance(-3);
        }
        if (exitV >= courseLen + courseLen * 0.5f) {
            exitV -= courseLen;
        }
        if (prevV < exitV && exitV <= curV) {
            if (sub->isFinished == 0) {
                leavePit();
                if (atLimit == 0) {
                    cond->onPitExit(sub->carIndex);
                }
            } else {
                setPitRequest(this, 3);
            }
            sub->pitFlags &= ~0x08;
        } else if (checkV <= curV) {
            if (atLimit == 0) {
                if (sub->fullThrottleHold != 0) {
                    setPitMessage(5);
                } else {
                    setPitMessage(4);
                }
            }
        } else if (sub->isFinished == 0) {
            setPitMessage(10);
        }
        break;
    }
    default: {
        if (sub->driverKind == 0 && sub->pitState != 1) {
            if (sub->pitFlags & 0x10) {
                float p1 = cond->pitPointDistance(1);
                if (prevV < p1 && p1 <= curV) {
                    enterPit();
                    if (sub->vx > 0.0f) {
                        cond->onPitEntry(sub->carIndex);
                    }
                }
            }
        } else {
            if ((sub->pitFlags & 0x10) &&
                pitSlotEntryIndex((unsigned int)conductor->pitManager.slotAt(sub->carIndex)) &&
                curV < courseLen) {
                enterPit();
                control.mode = 2;
                return;
            }
            if ((sub->pitFlags & 0x08) && atLimit == 0) {
                float p0 = cond->pitPointDistance(0);
                if (prevV < p0 && p0 <= curV) {
                    enterPit();
                }
            }
        }
        break;
    }
    }
}
