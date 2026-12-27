#include "core/race/car_physics.h"

struct DriverLine;
int changeDriverLine(DriverLine *line, int requested, int immediate);

int CarPhysics::leavePit() {
    CarStateSub *s = &state;
    CarControl *ctrl = &control;
    ctrl->mode = 0;
    if (!s->driverKind) {
        if (!changeDriverLine((DriverLine *)ctrl, 7, 0)) {
            return 0;
        }
    } else if (s->pitState == 2 || s->pitState == 4 || s->pitState == 3) {
        if (!changeDriverLine((DriverLine *)ctrl, 6, 0)) {
            return 0;
        }
    }
    s->pitState = 0;
    return 1;
}

int CarPhysics::preparePit() {
    CarStateSub *s = &state;
    bool change = false;
    if (s->pitState == 2 || s->pitState == 4 || s->pitState == 3) {
        change = true;
    }
    if (!s->driverKind && !s->pitState) {
        change = true;
    }
    if (change && !changeDriverLine((DriverLine *)&control, 6, 0)) {
        return 0;
    }
    s->pitState = 1;
    return 1;
}

int CarPhysics::enterPit() {
    CarStateSub *s = &state;
    if (!changeDriverLine((DriverLine *)&control, 3, 1)) {
        return 0;
    }
    s->pitState = 2;
    s->pitFlags |= 8;
    return 1;
}

int CarPhysics::approachPitBox() {
    CarStateSub *s = &state;
    if (!changeDriverLine((DriverLine *)&control, 4, 1)) {
        return 0;
    }
    s->pitState = 3;
    return 1;
}

int CarPhysics::exitPitBox() {
    CarStateSub *s = &state;
    if (!changeDriverLine((DriverLine *)&control, 3, 1)) {
        return 0;
    }
    s->pitState = 4;
    return 1;
}

int CarPhysics::setPitState5() {
    CarStateSub *s = &state;
    if (!changeDriverLine((DriverLine *)&control, 6, 0)) {
        return 0;
    }
    s->pitState = 5;
    return 1;
}

int CarPhysics::setPitState6() {
    CarStateSub *s = &state;
    if (!changeDriverLine((DriverLine *)&control, 6, 0)) {
        return 0;
    }
    s->pitState = 6;
    return 1;
}

int enterCarPitExitState(unsigned int car) {
    ((CarPhysics *)car)->state.pitState = 7;
    return 1;
}

int enterCarPitLaneState(unsigned int car) {
    ((CarPhysics *)car)->state.pitState = 8;
    return 1;
}
