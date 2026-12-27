#ifndef GT3_CORE_MENU_MENU_IMAGE_H
#define GT3_CORE_MENU_MENU_IMAGE_H

#include "core/graphics/vram.h"

struct MenuCoord {
    float base;
    float offset;
    float cur;
    float get() const { return cur; }
};

struct MenuImage {
    char pad0[28];
    const void *vtable;
    MenuCoord xAxis;
    MenuCoord yAxis;
    float width;
    float height;
    char pad40[64];
    float anchorX;
    float anchorY;
    char pad88[4];
    float scaleX;
    float scaleY;
    char pad94[16];
    float alpha;
    char pada8[4];
    int visible;
    char padb0[20];
    int borderStyle;
    float borderWidth;
    TexTable *textures;
    int drawMode;
    int texIndex;
};

extern "C" void drawRectangleLeftEdge(MenuImage *rect, unsigned int color);
extern "C" void drawRectangleRightEdge(MenuImage *rect, unsigned int color);
extern "C" void drawRectangleTopEdge(MenuImage *rect, unsigned int color);
extern "C" void drawRectangleBottomEdge(MenuImage *rect, unsigned int color);
extern "C" void drawRectangleShadow(MenuImage *rect);

#endif
