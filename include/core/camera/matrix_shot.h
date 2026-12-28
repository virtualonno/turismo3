#ifndef CORE_CAMERA_MATRIX_SHOT_H
#define CORE_CAMERA_MATRIX_SHOT_H

#include "core/camera/shot_state.h"
#include "core/camera/zoom_projection.h"

struct MatrixShot : ZoomProjection {
    char projectionTail[68];
    float range;
    char rangeTail[8];
    int elapsed;
    int elapsedState;
    float roll;
    char rollTail[24];
    unsigned seed;
    char seedTail[8];
    float fov, distance, yaw, sweep, direction, height, rise;
    float fromX, toX, fromZ, toZ;
    float duration, remaining;
    unsigned char grounded, updated;
    signed char stopped;

    void start(ShotState *view, float seconds);
    int update(ShotRace *race, void *input, ShotState *shot);
};

#endif
