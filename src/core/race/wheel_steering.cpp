#include "core/graphics/scene_light.h"
#include "core/race/car_physics.h"
#include <new>
#include "core/system/unit_arena_64.h"

float CarParamsSub::wheelToe(int wheel, float steer, float travel) {
    float angle = 0.0f;
    if (wheel < 2) {
        angle = steer;
        if (steer >= 0.0f) {
            angle *= steerRatio[wheel];
        } else {
            angle *= steerRatio[1 - wheel];
        }
    }
    float offset = toe[wheel >> 1];
    offset = (wheel & 1) ? offset : -offset;
    return angle + offset;
}

void CarPhysics::steerWheels() {
    CarStateSub *s = &state;
    CarParamsSub *p = &params;
    int i;
    for (i = 0; i < 4; ++i) {
        s->wheels[i].steer = p->wheelToe(i, s->steerAngle, 0.0f);
    }
    for (i = 0; i < 4; ++i) {
        s->orientation[i].cosSteer = raceSine(s->wheels[i].steer);
        s->orientation[i].sinSteer = raceCosine(s->wheels[i].steer);
    }
}
