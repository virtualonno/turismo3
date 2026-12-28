#ifndef CORE_GRAPHICS_CAR_LIGHT_H
#define CORE_GRAPHICS_CAR_LIGHT_H

#include "core/graphics/flare.h"

struct FlareAxis {
    float x, y, z, w;
};

// One car lamp. Its lengths scale the flare; an uneven lamp stretches it
// along axis.
struct CarLightEntry {
    FlareAxis axis;
    unsigned char axisTail[16];
    SceneVector direction;
    float directionPad;
    SceneVector position;
    float positionPad;
    float width, height;
    float sizePad;
    SceneVector center;
    float color[3];
    unsigned int falloff;
    int flags;
    unsigned char tail[0x80 - 0x6c];
};

#endif
