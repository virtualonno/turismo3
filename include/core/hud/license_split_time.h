#ifndef CORE_HUD_LICENSE_SPLIT_TIME_H
#define CORE_HUD_LICENSE_SPLIT_TIME_H

#include "core/graphics/prize_model.h"

class Surface;

class LicenseSplitTime {
    enum { NoFade, FadeIn, FadeOut };
    unsigned int time;
    float opacity;
    signed char fade;
    unsigned char split;

public:
    LicenseSplitTime() : time(0), opacity(0.0f), fade(NoFade) {}
    void reset(unsigned int value, int index);
    void advance();
    void draw(Surface *, unsigned char r, unsigned char g, unsigned char b, int x, int y);
};

struct LicensePrizeRenderer {
    PrizeBase base;
    int category;
    unsigned int grade;
    void render(void *surface, float opacity);
};

#endif
