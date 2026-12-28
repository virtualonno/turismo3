#ifndef CORE_HUD_HUD_TEXTURE_H
#define CORE_HUD_HUD_TEXTURE_H

#include "core/graphics/pgl.h"

/* The HUD texture environment points at the GS register block at +0x18. */
struct HudTexEnv {
    unsigned char envHeader[0x18];
    PglTexture *tex;
};

HudTexEnv *displayTexture(const char *name);
void drawHudTexture(HudTexEnv *texture, float x, float y, int alignX, int alignY);
void drawHudRectangle(int x, int y, int width, int height);
int alignedDisplayPosition(int pos, int size, int alignment);
float alignedDisplayPosition(float pos, float size, int alignment);

struct FontDisplay;
extern FontDisplay hudFontDisplay;
extern "C" void endDisplayPass(FontDisplay *display);

inline int hudTextureSize(int dimension) {
    int size = 1;
    while (size <= 1024 && size < dimension) size <<= 1;
    return size;
}

struct HudPoint {
    float x, y, z;
};

extern "C" float *allocateHudVertices(int units);
extern "C" void submitHudStrip(float *vertices, void *, void *, void *, int count);

inline void submitHudRectangle(int x, int y, int width, int height) {
    float *v = allocateHudVertices(3);
    v[0] = x;
    v[1] = y;
    v[2] = 0.0f;
    v[3] = x + width;
    v[4] = y;
    v[5] = 0.0f;
    v[6] = x;
    v[7] = y + height;
    v[8] = 0.0f;
    v[9] = x + width;
    v[10] = y + height;
    v[11] = 0.0f;
    submitHudStrip(v, 0, 0, 0, 4);
}

#endif
