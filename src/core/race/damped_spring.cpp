#include "core/camera/return_spring.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include <new>

struct TrackingSpring {
    float value, target, velocity;

    void reset(float initial);
    float update(float input, float gain);
};

void TrackingSpring::reset(float initial) {
    value = target = initial;
    velocity = 0.0f;
}

float TrackingSpring::update(float input, float gain) {
    target = input;
    float force = (input - value) * 30.0f;
    if (value < input)
        force *= gain;
    velocity += (force + velocity * -10.0f) / 60.0f;
    if (velocity > 10.0f)
        velocity = 10.0f;
    if (velocity < -30.0f)
        velocity = -30.0f;
    value += velocity / 60.0f;
    return value;
}

void ReturnSpring::reset(float initial) {
    value = initial;
    velocity = 0.0f;
    update();
    value = initial;
}

float ReturnSpring::update() {
    velocity += ((0.0f - value) * 30.0f + velocity * -10.0f) / 60.0f;
    if (velocity > 900.0f)
        velocity = 900.0f;
    if (velocity < -900.0f)
        velocity = -900.0f;
    value += velocity / 60.0f;
    return value;
}
