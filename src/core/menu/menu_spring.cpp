#include "core/menu/menu_spring.h"
#include "core/system/video_mode.h"

namespace gt2k_menu {

// Both steps advance a sixtieth of a second and use up the force gathered since the last one.
MenuSpring &MenuSpring::step(float damping) {
    float dt = 1.0f / 60.0f;
    velocity += force * dt;
    force = 0.0f;
    velocity -= velocity * damping * dt;
    position += velocity * dt;
    return *this;
}

MenuSpring &MenuSpring::step(float damping, float accelScale) {
    float dt = 1.0f / 60.0f;
    velocity += force * (accelScale * dt);
    force = 0.0f;
    velocity -= velocity * (damping * dt);
    position += velocity * dt;
    return *this;
}

// The rate is for a 60 Hz frame; PAL frames take a larger share to move as fast.
MenuSpring &MenuSpring::lerp(float target, float rate) {
    rate *= 60.0f / VideoFrameRate;
    position += (target - position) * rate;
    return *this;
}

} // namespace gt2k_menu
