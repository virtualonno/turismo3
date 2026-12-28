#ifndef CORE_CAMERA_LAP_SHOT_H
#define CORE_CAMERA_LAP_SHOT_H

#include "core/camera/rotation_damper.h"
#include "core/camera/shot_state.h"
#include "core/camera/zoom_projection.h"

/* Watches a car from a fixed boom offset while the mount sways. */
struct LapShot : ZoomProjection {
    unsigned char projectionTail[68];
    float range;
    unsigned char rangeTail[8];
    int active, activeState;
    float roll;
    int mode, duration, delay;
    unsigned char delayTail[12];
    unsigned seed;
    float boom[3];
    unsigned char boomTail[12];
    float fov;
    int inCameraRange;
    MountOffset pitchSway, yawSway, sideSway, forwardSway;
    unsigned char swayTail[384 - 340];
    int target, lap;
    float scale;

    void start(void *course, float seconds);
    void configure(void *course, int lapIndex, int car);
    int update(ShotRace *race, void *input, ShotState *shot);
};

#endif
