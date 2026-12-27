#include "core/race/car_physics.h"
#include "core/ai/course_line.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/state_fields.h"
#include "core/race/driver_controls.h"
#include "core/race/driver_line.h"

struct ProximitySectorFlags {
    unsigned char pad00[180];
    unsigned char flags[8];
};

int selectPassLineA(CourseLineAccessor *self, int mode, int posIdx, float dist);
int selectPassLineB(CourseLineAccessor *self, int mode, int posIdx, float dist);
int changeDriverLine(DriverLine *line, int requested, int immediate);

float driverLineBrakingMargin(void) {
    return 50.0f;
}

void resetSlotFlags(SlotFlags *p) {
    p->mask = 0;
    unsigned char *end = p->flags + 7;
    for (int i = 7; i >= 0; --i)
        *end-- = 0;
}

void markProximitySector(ProximitySectorFlags *sector, float dist, float y, float x,
                         float maxY, float minY, float maxX) {
    if (dist > 20.0f) {
        return;
    }
    if (y > maxY) {
        if (x < -maxX) {
            sector->flags[1] = 2;
        } else if (x > maxX) {
            sector->flags[2] = 2;
        } else {
            sector->flags[0] = 2;
            if (x > 0.0f) {
                sector->flags[2] = 1;
            } else {
                sector->flags[1] = 1;
            }
        }
    } else if (y < -minY) {
        if (x < -maxX) {
            sector->flags[5] = 2;
        } else if (x > maxX) {
            sector->flags[6] = 2;
        } else {
            sector->flags[7] = 2;
            if (x > 0.0f) {
                sector->flags[6] = 1;
            } else {
                sector->flags[5] = 1;
            }
        }
    } else {
        if (x < 0.0f) {
            sector->flags[3] = 2;
            if (y > 0.0f) {
                sector->flags[1] = 1;
            } else {
                sector->flags[5] = 1;
            }
        } else {
            sector->flags[4] = 2;
            if (y > 0.0f) {
                sector->flags[2] = 1;
            } else {
                sector->flags[6] = 1;
            }
        }
    }
}

void raiseDriverCaution(DriverControls *driver, float distance, float speed) {
    float level = 0.0f;
    if (speed > 10.0f) level = 1.0f;
    else if (speed > 0.2777778f && distance / speed < 3.0f) level = 0.5f;
    if (level == 0.0f && distance < 2.0f) level = 0.25f;
    if (driver->caution < level) driver->caution = level;
}

void choosePassingLine(DriverLine *line) {
    CourseLineAccessor *lane = (CourseLineAccessor *)line->lane;
    CarStateSub *state = &line->car->state;
    if (line->laneTimer > 0) --line->laneTimer;
    int clear = 1;
    if (line->index == 4) return;
    if (line->index == 3) {
        if ((line->nearLeft && line->blockedLeft) || (line->nearRight && line->blockedRight)) line->throttle *= 0.5f;
        clear = 0;
    }
    if (line->maneuver > 0 && (line->maneuver < 3 || line->maneuver == 5)) clear = 0;
    float caution = line->caution;
    if (line->laneTimer > 0) return;
    if (clear && caution > 0.0f) {
        int current = line->index;
        int right = -1, left = -1;
        if (!line->blockedLeft) left = selectPassLineA(lane, current, line->point, state->progress);
        if (!line->blockedRight) right = selectPassLineB(lane, current, line->point, state->progress);
        int target = -1;
        while (target < 0) {
            if (line->type == 1) {
                if (left >= 0) { target = left; break; }
            } else if (line->type == 2) {
                if (right >= 0) { target = right; break; }
            }
            if (left >= 0 && line->maneuver != 3) { target = left; break; }
            if (right >= 0 && line->maneuver != 4) target = right;
            break;
        }
        if (target >= 0) {
            changeDriverLine(line, target, 0);
            line->laneTimer = raceFramesPerSecond / 2;
            return;
        }
    }
    line->throttle *= 1.0f - caution;
    if (!clear) return;
    if (!(line->ahead + line->blockedLeft + line->blockedRight + line->nearLeft + line->nearRight)) {
        changeDriverLine(line, 6, 0);
        return;
    }
    int right = line->nearRight, left = line->nearLeft;
    int both = left && right;
    int any = left || right;
    if (any && !both) {
        int current = line->index;
        if (left && line->maneuver != 4) {
            int target = selectPassLineB(lane, current, line->point, state->progress);
            if (target != -1) {
                changeDriverLine(line, target, 0);
                return;
            }
        }
        if (right && line->maneuver != 3) {
            int target = selectPassLineA(lane, current, line->point, state->progress);
            if (target != -1) changeDriverLine(line, target, 0);
        }
    }
}
