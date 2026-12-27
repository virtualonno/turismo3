#include "core/camera/rotation_damper.h"
#include "core/race/car_physics.h"
#include "core/system/pdistd_random.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include <new>

long shotRandomSeed();

void ShotSpring::reset() {
    seed = (unsigned)shotRandomSeed();
    strength = 0;
    duration = 0;
    target = 0;
    position = 0;
    velocity = 0;
}

// Picks a new random target once activity exceeds the selection threshold.
void ShotSpring::updateTarget(float activity) {
    pdistd::nextRandom(&seed);
    float chance = pdistd::randFloat01(&seed);
    if (duration < 2) {
        ++duration;
        return;
    }
    duration = 0;
    if (activity < 0.0f) activity = -activity;
    if (activity > 1.0f) activity = 1.0f;
    activity = activity * -0.15749991f + 0.9933333f;
    if (activity < chance) {
        pdistd::nextRandom(&seed);
        chance = ((pdistd::randFloat01(&seed) * 0.8f + 0.2f) * 256.0f - 128.0f) * 0.8f;
        if (target >= 120.32f && chance > 0.0f) chance = -chance;
        target = (pdistd::randFloat01(&seed) * 0.8f + 0.2f) * 256.0f - 128.0f;
        strength = 0;
    }
}

float shotSpringGain(unsigned int param_0) {
    return *(float *)(unsigned char *)(unsigned int)param_0 * 0.0078125f;
}

void ShotSpring::step(float activity) {
    updateTarget(activity);
    if (strength <= 0) ++strength;
    velocity += (strength * 60.0f * (target - position) + velocity * -10.0f) / raceFramesPerSecond;
    position += velocity / raceFramesPerSecond;
}
