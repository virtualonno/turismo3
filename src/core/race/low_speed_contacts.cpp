#include "core/race/dynamics_conductor.h"
#include "core/race/r5900_math.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"

int checkLowSpeedContacts(CarPhysics *car, float *ratio) {
    CarStateSub *state = &car->state;
    *ratio = 0.0f;
    int count = 0;
    for (int i = 0; i < 4; ++i) {
        if (car->contacts[i].secondary & 4) ++count;
    }
    if (count < 4) return 0;
    float x = state->velocity[0], y = state->velocity[1], z = state->velocity[2];
    float speed = eeSqrtf(x * x + y * y + z * z);
    if (speed > contactSpeedLimit) return 0;
    *ratio = speed / contactSpeedLimit;
    return 1;
}
