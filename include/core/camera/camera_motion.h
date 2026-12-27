#ifndef CORE_CAMERA_CAMERA_MOTION_H
#define CORE_CAMERA_CAMERA_MOTION_H

// Both clamp to one either way; a shake is stored in 128ths.
float cameraShakeClampedLevel(unsigned shake);
float cameraSpringClampedLevel(unsigned spring);

// Integrators that give a car-mounted camera its sway, jolts and vibration.
struct DampedInput {
    float velocity, value, previous;

    void reset(float initial, float input);
};

struct CameraSpring : DampedInput {
    float advance(float input);
    float level() { return cameraSpringClampedLevel(reinterpret_cast<unsigned>(this)); }
};

struct CameraShake {
    float value, target, velocity;

    void retarget(unsigned *seed);
    void advance(unsigned *seed, float strength);
    float level() { return cameraShakeClampedLevel(reinterpret_cast<unsigned>(this)); }
};

void resetTriple(unsigned *values);

#endif
