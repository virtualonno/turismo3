#ifndef CORE_CAMERA_MATRIX_SHOT_H
#define CORE_CAMERA_MATRIX_SHOT_H

#include "core/camera/shot_state.h"
#include "core/camera/zoom_projection.h"

struct MatrixShot : ZoomProjection {
    char pad8c[68];
    float range;
    char padd4[8];
    int elapsed;
    int pade0;
    float roll;
    char pade8[24];
    unsigned seed;
    char pad104[8];
    float fov, distance, yaw, sweep, direction, height, rise;
    float fromX, toX, fromZ, toZ;
    float duration, remaining;
    unsigned char grounded, updated;
    signed char stopped;

    void start(ShotState *view, float seconds);
    int update(ShotRace *race, void *input, ShotState *shot);
};

#endif
