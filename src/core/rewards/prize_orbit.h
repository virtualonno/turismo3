#ifndef GT3_CORE_REWARDS_PRIZE_ORBIT_H
#define GT3_CORE_REWARDS_PRIZE_ORBIT_H

namespace gt2k_menu {

struct PrizeOrbit {
    float yaw, drag;
    float angles[4];
    float speed, radius, diameter, width;
    signed char count;
    int spinning;

    void update() __asm__("update__15CarGetSpinState");
    void initialize(const float *halfLengths, const float *widths);
};

} // namespace gt2k_menu

#endif
