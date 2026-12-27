#ifndef CORE_CAMERA_LAP_SHOT_H
#define CORE_CAMERA_LAP_SHOT_H

#include "core/camera/rotation_damper.h"
#include "core/camera/shot_state.h"
#include "core/camera/zoom_projection.h"

/* Watches a car from a fixed boom offset while the mount sways. */
struct LapShot : ZoomProjection {
    unsigned char pad8c[68];
    float range;
    unsigned char padd4[8];
    int active, pade0;
    float roll;
    int mode, duration, delay;
    unsigned char padf4[12];
    unsigned seed;
    float boom[3];
    unsigned char pad110[12];
    float fov;
    int inCameraRange;
    MountOffset pitchSway, yawSway, sideSway, forwardSway;
    unsigned char pad154[384 - 340];
    int target, lap;
    float scale;

    void start(void *course, float seconds);
    void configure(void *course, int lapIndex, int car);
    int update(ShotRace *race, void *input, ShotState *shot);
};

#endif
