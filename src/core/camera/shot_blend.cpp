#include "core/race/camera_slots.h"
#include <new>
#include "core/system/unit_arena_64.h"

struct ShotBlend {
    float value, unused, target, rate, input;
    int state, active;
};

void CameraTrack::reset(const CameraOrigin *origin) {
    deltaX = 0.0f;
    deltaY = 0.0f;
    elapsed = 0.0f;
    previousX = x = origin->x;
    previousY = y = origin->y;
}

void advanceShotBlend(ShotBlend *blend, float input) {
    float target = blend->target;
    if (blend->value < target) {
        blend->value += 0.01f;
        if (blend->value >= target) blend->value = target;
    }
    if (blend->value > target) {
        blend->value -= 0.01f;
        if (blend->value <= target) blend->value = target;
    }
    if (blend->value > 0.3f) blend->value = 0.3f;
    blend->input = input;
    blend->active = 1;
}
