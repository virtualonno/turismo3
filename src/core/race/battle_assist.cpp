#include "core/race/race_limits.h"

RaceLimits singlePlayerLimits = {
    80, 0, 0, 0,
    {{100, 100, 100, 100}, {100, 100, 100, 100}},
    {100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100},
    {0, 0, 0, 0}, {0, 0, 0, 0},
    100, 0, 2, 0, 10, 15, 3, 0, 10, 20, 4, 0, 0, 0, 100, 0
};

extern "C" int configureBattle(void *out, int mode) {
    unsigned char *limits = (unsigned char *)out;
    int enabled = 0;
    switch (mode) {
    case 1:
        limits[34] = 0;
        limits[40] = 15;
        limits[41] = 20;
        limits[42] = 100;
        enabled = 1;
        break;
    case 2:
        limits[40] = 20;
        limits[42] = 20;
        limits[41] = 10;
        limits[34] = 0;
        enabled = 1;
        break;
    default:
        limits[42] = 0;
        limits[40] = 0;
        limits[41] = 0;
        limits[34] = 255;
    }
    return enabled;
}

int configureRaceAssist(unsigned char *limits, int mode) {
    switch (mode) {
    case 1:
        limits[47] = 2;
        limits[48] = 6;
        limits[49] = 8;
        limits[50] = 0;
        limits[51] = 30;
        limits[52] = 5;
        limits[44] = 42;
        limits[45] = 30;
        limits[46] = 9;
        break;
    case 2:
        limits[47] = 2;
        limits[48] = 6;
        limits[49] = 4;
        limits[50] = 0;
        limits[51] = 15;
        limits[52] = 5;
        limits[44] = 21;
        limits[45] = 30;
        limits[46] = 9;
        break;
    default:
        limits[47] = 0;
        limits[48] = 0;
        limits[49] = 0;
        limits[51] = 0;
        limits[52] = 0;
        limits[44] = 0;
        limits[45] = 0;
        limits[46] = 0;
    }
    return mode != 0;
}
