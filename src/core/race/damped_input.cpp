#include "core/camera/camera_motion.h"
#include "core/system/unit_arena_64.h"
#include <new>

float CameraSpring::advance(float input) {
    velocity += (input - previous + velocity * -12.0f) / 60.0f;
    value += velocity / 60.0f;
    previous = input;
    return value;
}

void DampedInput::reset(float initial, float input) {
    velocity = 0.0f;
    value = initial;
    previous = input;
}

float cameraSpringClampedLevel(unsigned int param_0) {
    float val_1;

    val_1 = *(float *)(unsigned char *)(param_0 + 4);
    if (val_1 < -1.0f) {
        val_1 = -1.0f;
    }
    if (1.0f < val_1) {
        val_1 = 1.0f;
    }
    return val_1;
}
