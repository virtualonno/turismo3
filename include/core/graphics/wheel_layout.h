#ifndef CORE_GRAPHICS_WHEEL_LAYOUT_H
#define CORE_GRAPHICS_WHEEL_LAYOUT_H

#include "core/graphics/pgl.h"

struct ModelResource;

/* The file tire/n<number>: how a tire is textured. */
struct WheelAsset {
    unsigned magic, base;
    unsigned char headerTail[8];
    unsigned int span;   /* texture U extent wrapped once around the tire */
    int flags;           /* bit 0 lets the tread blur, bit 1 gives the tire both sidewalls */
    float scale;         /* tire shininess */
    void *payload;       /* TexTable * */

    void fixup();
};

struct WheelTexture : WheelAsset {
    int upload();
};

struct WheelLayout {
    unsigned magic;
    WheelLayout *base;
    unsigned headerReserved, length, flags, layoutReserved[2];
    ModelResource *resource;

    void fixup();
    int axle(int wheel) const;
    int variant(int fallback, int wheel) const;
    int mirrored(int wheel) const;
};

#endif
