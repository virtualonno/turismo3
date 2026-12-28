#ifndef GT3_CORE_RACE_WHEEL_LIMITS_H
#define GT3_CORE_RACE_WHEEL_LIMITS_H

struct WheelLimits {
    unsigned char mode[4];
    unsigned char values[3][8];
    unsigned char pad[4];
    unsigned char clampValue;
    unsigned char limit;
    unsigned char limitTail[6];
};

#endif
