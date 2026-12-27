#ifndef CORE_CAMERA_ROTATION_DAMPER_H
#define CORE_CAMERA_ROTATION_DAMPER_H

#include "core/camera/shot_state.h"
#include "core/system/virtual_slot.h"

/* A shot's recent headings and the change between them, newest first. */
struct ShotAngleHistory {
    long count;
    float angles[128], deltas[128];
    ShotCurve curve;
    void reset(float angle);
    void push(float angle);
    float predict(float rate);
};

struct ShotSpring {
    float position, target;
    short strength, duration;
    float velocity;
    unsigned seed;
    void reset();
    void updateTarget(float activity);
    void step(float activity);
};

// Scales a sway position, stored in 128ths, to one either way.
float mountOffsetNormalized(unsigned int offset);

/* A camera offset that wanders by springing toward random targets. */
struct MountOffset {
    float position, target, velocity;

    void clear();
    float level() { return mountOffsetNormalized(reinterpret_cast<unsigned int>(this)); }
};

/* Turns a camera toward a heading at a limited rate. */
struct RotationDamperState {
    ShotAngleHistory history;
    float angle, limit;
    int mode;
    float velocity;
    ShotSpring spring;
    ShotCurve curve;
    const VirtualSlot *dispatch;
};

#endif
