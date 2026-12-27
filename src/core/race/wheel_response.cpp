#include "core/race/car_physics.h"
#include "core/race/dynamics_conductor.h"
#include <new>
#include "core/system/unit_arena_64.h"

extern "C" void updateWheelOffsets(CarPhysics *car) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    float front = state->axes[0][2] * params->axleDistance[0];
    float rear = state->axes[0][2] * params->axleDistance[1];
    float frontTrack = state->axes[1][2] * params->halfTrack[0];
    float rearTrack = state->axes[1][2] * params->halfTrack[1];
    state->wheels[0].offset[2] = -frontTrack + front;
    state->wheels[1].offset[2] = frontTrack + front;
    state->wheels[2].offset[2] = -rearTrack - rear;
    state->wheels[3].offset[2] = rearTrack - rear;
}

extern "C" void updateWheelSpeeds(CarPhysics *car) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    float fx = state->axes[0][0] * params->axleDistance[0];
    float fy = state->axes[0][1] * params->axleDistance[0];
    float rx = state->axes[0][0] * params->axleDistance[1];
    float ry = state->axes[0][1] * params->axleDistance[1];
    float tx = state->axes[1][0] * params->halfTrack[0];
    float ty = state->axes[1][1] * params->halfTrack[0];
    float ux = state->axes[1][0] * params->halfTrack[1];
    float uy = state->axes[1][1] * params->halfTrack[1];
    state->wheels[0].offset[0] = -tx + fx;
    state->wheels[0].offset[1] = -ty + fy;
    state->wheels[1].offset[0] = tx + fx;
    state->wheels[1].offset[1] = ty + fy;
    state->wheels[2].offset[0] = -ux - rx;
    state->wheels[2].offset[1] = -uy - ry;
    state->wheels[3].offset[0] = ux - rx;
    state->wheels[3].offset[1] = uy - ry;
}

extern "C" {

void updateWheelMotion(CarPhysics *car) {
    updateWheelOffsets(car);
    updateWheelSpeeds(car);
}

}
