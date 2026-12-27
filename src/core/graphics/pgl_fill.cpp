#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl.h"

extern "C" {
/* Masks scan lines: a fixed parity, or one that follows the field. */
void pglDrawMode(int mode) {
    PglState *pgl = pglContext();
    switch (mode) {
    case PGL_MASK_NONE: pgl->scanmsk.mask = 0; break;
    case PGL_MASK_EVEN_LINES: pgl->scanmsk.mask = 2; break;
    case PGL_MASK_ODD_LINES: pgl->scanmsk.mask = 3; break;
    case PGL_MASK_CURRENT_FIELD: pgl->scanmsk.mask = pgl->field | 2; break;
    case PGL_MASK_OTHER_FIELD: pgl->scanmsk.mask = pgl->field ^ 3; break;
    }
    pgl->dirty |= DIRTY_SCANMSK;
}

void pglSetPlane(float x, float y, float z, float w) {
    PglState *pgl = pglContext();
    pgl->plane[0] = x;
    pgl->plane[1] = y;
    pgl->plane[2] = z;
    pgl->plane[3] = w;
}

void pglSetTint(float red, float green, float blue, float alpha) {
    PglState *pgl = pglContext();
    pgl->tint[0] = red * 255.0f;
    pgl->tint[1] = green * 255.0f;
    pgl->tint[2] = blue * 255.0f;
    pgl->tint[3] = alpha * 128.0f;
}

/* Fills a rectangle, given by two corners, with one sprite. */
void pglFillRect(int x0, int y0, int x1, int y1) {
    PglState *pgl = pglContext();
    int shift = pgl->halfHeight ? 3 : 4;
    __pglFlushVertices();
    unsigned long prim = (pgl->primitive | GS_PRIM_SPRITE) & ~GS_PRIM_TME;
    long start = ((pgl->drawBuffer.top + (y0 << shift)) << 16) | (pgl->drawBuffer.left + (x0 << 4));
    long end = ((pgl->drawBuffer.top + (y1 << shift)) << 16) | (pgl->drawBuffer.left + (x1 << 4));
    PglRegisterWrite *packet = (PglRegisterWrite *)pgl->packet;
    openPacket(pgl, packet, 5);
    PglRegisterWrite *out = packet + 1;
    PUT_REGISTER(out, 0x1000000000008004L, GS_REG_AD);
    PUT_REGISTER_WORDS(out, pgl->color, 0x3f800000, GS_REG_RGBAQ);
    PUT_REGISTER(out, prim, GS_REG_PRIM);
    PUT_REGISTER_WORDS(out, start, pgl->depthFog, GS_REG_XYZF3);
    PUT_REGISTER_WORDS(out, end, pgl->depthFog, GS_REG_XYZF2);
}

/* Fills a rectangle as sprites split at every 64-pixel column. */
void pglFillStrip(int x0, int y0, int x1, int y1) {
    PglState *pgl = pglContext();
    int shift = pgl->halfHeight ? 3 : 4;
    __pglFlushVertices();
    unsigned short prim = (pgl->primitive | GS_PRIM_SPRITE) & ~GS_PRIM_TME;
    if (x1 < x0) {
        int swap = x0;
        x0 = x1;
        x1 = swap;
    }
    int strips = ((x1 - 1) >> 6) - (x0 >> 6);
    long x = x0 << 4;
    long right = x1 << 4;
    PglRegisterWrite *packet = (PglRegisterWrite *)pgl->packet;
    openPacket(pgl, packet, strips * 2 + 5);
    PglRegisterWrite *out = packet + 1;
    PUT_REGISTER(out, GIF_PACKED_AD(strips * 2 + 4), GS_REG_AD);
    PUT_REGISTER_WORDS(out, pgl->color, 0x3f800000, GS_REG_RGBAQ);
    PUT_REGISTER(out, prim, GS_REG_PRIM);
    unsigned int depth = pgl->depthFog;
    unsigned long top = *(const unsigned int *)&pgl->drawBuffer.left + (y0 << (shift + 16));
    unsigned long bottom = *(const unsigned int *)&pgl->drawBuffer.left + (y1 << (shift + 16));
    int remaining;
    while ((remaining = strips--)) {
        long next = (x + 1024) & ~1008;
        PUT_REGISTER_WORDS(out, top + x, depth, GS_REG_XYZF3);
        PUT_REGISTER_WORDS(out, bottom + next, depth, GS_REG_XYZF2);
        x = next;
    }
    PUT_REGISTER_WORDS(out, top + x, depth, GS_REG_XYZF3);
    PUT_REGISTER_WORDS(out, bottom + right, depth, GS_REG_XYZF2);
}
}
