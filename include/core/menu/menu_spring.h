#ifndef GT3_CORE_MENU_MENU_SPRING_H
#define GT3_CORE_MENU_MENU_SPRING_H

namespace gt2k_menu {

struct MenuSpring {
    float force;
    float velocity;
    float position;

    MenuSpring() {
        force = 0.0f;
        velocity = 0.0f;
        position = 0.0f;
    }

    MenuSpring(float pos) {
        force = 0.0f;
        velocity = 0.0f;
        position = pos;
    }

    void setPosition(float pos) {
        force = 0.0f;
        velocity = 0.0f;
        position = pos;
    }

    void moveTo(float pos) { position = pos; }
    float getPosition() const { return position; }
    void translate(float distance) { position += distance; }
    void translateBack(float distance) { position -= distance; }

    MenuSpring &step(float damping);
    MenuSpring &step(float damping, float accelScale);
    MenuSpring &lerp(float target, float rate);
};

// Springs that move a point: each axis settles on its own.
struct MenuSpringPair {
    MenuSpring x, y;
};

struct MenuSpringVector {
    MenuSpring x, y, z;
};

} // namespace gt2k_menu

#endif
