#include "core/graphics/pgl.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_state.h"

/* A textured sprite as one packed REGLIST transfer: the primitive and color,
   then the texel and position of each corner. */
struct PglTexSprite {
    unsigned long tag, registers;
    unsigned long prim;
    unsigned int color, q;
    unsigned long texStart;
    unsigned int start, startDepth;
    unsigned long texEnd;
    unsigned int end, endDepth;
};

#define SET_LIST_TAG(sprite, value, list) do { \
        PglTexSprite *head = (sprite); \
        head->tag = (value); \
        head->registers = (list); \
    } while (0)

/* Each stores REGLIST entries and advances the cursor. */
#define PUT_PAIR(cursor, first, second) do { \
        unsigned long *entry = (cursor); \
        (cursor) += 2; \
        entry[0] = (first); \
        entry[1] = (second); \
    } while (0)
#define PUT_LONG(cursor, data) do { \
        *(cursor) = (data); \
        (cursor)++; \
    } while (0)
#define PUT_WORDS(cursor, low, high) do { \
        ((unsigned int *)(cursor))[0] = (low); \
        ((unsigned int *)(cursor))[1] = (high); \
        (cursor)++; \
    } while (0)
/* One corner of a sprite: its texel, then its position and depth. */
#define PUT_CORNER(cursor, texel, position, z) do { \
        PUT_LONG(cursor, texel); \
        PUT_WORDS(cursor, position, z); \
    } while (0)

static inline void fillTexSprite(PglTexSprite *out, int prim, unsigned int color, unsigned int depth,
                                 unsigned int start, unsigned int end,
                                 unsigned long texStart, unsigned long texEnd) {
    /* PRIM, RGBAQ, then UV and XYZF3, UV and XYZF2. */
    SET_LIST_TAG(out, 0x6400000000008001L, 0x43c310);
    out->prim = prim;
    out->color = color;
    out->q = 0x3f800000;
    out->texStart = texStart;
    out->start = start;
    out->startDepth = depth;
    out->texEnd = texEnd;
    out->end = end;
    out->endDepth = depth;
}

/* Emits a sprite whose corners are already packed: 12.4 window positions and
   12.4 texels, y in the upper half. */
static inline void putTexSprite(unsigned int start, unsigned int end,
                                unsigned long texStart, unsigned long texEnd) {
    PglState *pgl = pglContext();
    unsigned int *packet = pgl->packet;
    PglTexSprite *out = (PglTexSprite *)(packet + 4);
    int prim = pgl->primitive | (GS_PRIM_SPRITE | GS_PRIM_TME | GS_PRIM_FST);
    unsigned int depth = pgl->depthFog;
    unsigned int color = pgl->scaledColor;
    openPacket(pgl, packet, 4);
    fillTexSprite(out, prim, color, depth, start, end, texStart, texEnd);
}

extern "C" {
/* Draws a textured rectangle between two corners, in whole scissor-relative
   pixels and texels. Texels are sampled at their centers. */
void pglTexRecti(int x0, int y0, int x1, int y1, int srcU0, int srcV0, int srcU1, int srcV1) {
    PglState *pgl = pglContext();
    int shift = pgl->halfHeight ? 3 : 4;
    x0 += pgl->scissorX;
    x0 <<= 4;
    x0 += pgl->drawBuffer.left;
    x1 += pgl->scissorX;
    x1 <<= 4;
    y0 <<= shift;
    y1 = (y1 << shift) + (pgl->scissorY << 4) + pgl->drawBuffer.top;
    y0 += pgl->scissorY << 4;
    y0 += pgl->drawBuffer.top;
    x1 += pgl->drawBuffer.left;
    unsigned long texStart = (unsigned long)((srcV0 << 16) | (srcU0 & 0xffff));
    unsigned long texEnd = (unsigned long)((srcV1 << 16) | (srcU1 & 0xffff));
    unsigned int start = (y0 << 16) | x0;
    unsigned int end = (y1 << 16) | x1;
    __pglFlushVertices();
    pgl = pglContext();
    unsigned int *packet = pgl->packet;
    PglTexSprite *out = (PglTexSprite *)(packet + 4);
    int prim = pgl->primitive | (GS_PRIM_SPRITE | GS_PRIM_TME | GS_PRIM_FST);
    unsigned int depth = pgl->depthFog;
    unsigned int color = pgl->scaledColor;
    /* Both texel halves become sixteenths, sampled at the texel's center. */
    texStart <<= 4;
    texEnd <<= 4;
    texStart += 0x80008;
    texEnd += 0x80008;
    openPacket(pgl, packet, 4);
    fillTexSprite(out, prim, color, depth, start, end, texStart, texEnd);
}

/* Draws a textured rectangle between two corners, in scissor-relative pixels.
   Texels are sampled at their centers. */
void pglTexRectf(float x0, float y0, float x1, float y1, float srcU0, float srcV0, float srcU1, float srcV1) {
    PglState *pgl = pglContext();
    int scale = pgl->halfHeight ? 8 : 16;
    float originX = pgl->scissorX << 4;
    float originY = pgl->scissorY << 4;
    int left = pgl->drawBuffer.left + (int)(originX + x0 * 16.0f);
    int top = pgl->drawBuffer.top + (int)(originY + y0 * scale);
    int right = pgl->drawBuffer.left + (int)(originX + x1 * 16.0f);
    int bottom = pgl->drawBuffer.top + (int)(originY + y1 * scale);
    int texLeft = (int)(srcU0 * 16.0f) + 8;
    int texTop = (int)(srcV0 * 16.0f) + 8;
    int texRight = (int)(srcU1 * 16.0f) + 8;
    int texBottom = (int)(srcV1 * 16.0f) + 8;
    int startX = left & 0xffff, endX = right & 0xffff;
    unsigned int start = (top << 16) | startX;
    unsigned int end = (bottom << 16) | endX;
    int startU = texLeft & 0xffff, endU = texRight & 0xffff;
    unsigned long texStart = (texTop << 16) | startU;
    unsigned long texEnd = (texBottom << 16) | endU;
    __pglFlushVertices();
    putTexSprite(start, end, texStart, texEnd);
}

/* Draws a textured rectangle as sprites split at every 32-pixel column. */
void pglTexRect(float x0, float y0, float x1, float y1, float srcU0, float srcV0, float srcU1, float srcV1) {
    PglState *pgl = pglContext();
    float scale = 16.0f;
    if (pgl->halfHeight)
        scale = 8.0f;
    __pglFlushVertices();
    unsigned long prim = (unsigned short)(pgl->primitive | (GS_PRIM_SPRITE | GS_PRIM_TME | GS_PRIM_FST));
    float originX = pgl->scissorX * 16.0f;
    float originY = pgl->scissorY * 16.0f;
    int left = pgl->drawBuffer.left + (int)(originX + x0 * 16.0f);
    int top = pgl->drawBuffer.top + (int)(originY + y0 * scale);
    int right = pgl->drawBuffer.left + (int)(originX + x1 * 16.0f);
    int bottom = pgl->drawBuffer.top + (int)(originY + y1 * scale);
    int texLeft = (int)(srcU0 * 16.0f + 8.0f);
    int texTop = (int)(srcV0 * 16.0f + 8.0f);
    int texRight = (int)(srcU1 * 16.0f + 8.0f);
    int texBottom = (int)(srcV1 * 16.0f + 8.0f);
    if (right < left) {
        int swap = left;
        left = right;
        right = swap;
        swap = texLeft;
        texLeft = texRight;
        texRight = swap;
    }
    long x = left, endX = right;
    long u = texLeft, endU = texRight;
    int strips = ((right - 1) >> 9) - (left >> 9);
    int width = right - left;
    int texWidth = texRight - texLeft;
    if (width == 0)
        return;
    PglRegisterWrite *packet = (PglRegisterWrite *)pgl->packet;
    openPacket(pgl, packet, strips * 2 + 5);
    unsigned long *out = (unsigned long *)(packet + 1);
    /* RGBAQ and PRIM once, then UV and XYZF3, UV and XYZF2 for each sprite. */
    PUT_PAIR(out, 0x2400000000000001L, 1);
    PUT_WORDS(out, pgl->scaledColor, 0x3f800000);
    PUT_LONG(out, prim);
    unsigned int depth = pgl->depthFog;
    long startY = top << 16, endY = bottom << 16;
    long startV = texTop << 16, endV = texBottom << 16;
    PUT_PAIR(out, (long)((strips + 1) | 0x8000) | (0x8800L << 47), 0x43c3);
    int remaining;
    while ((remaining = strips--)) {
        long next = (x + 512) & ~496;
        long nextU = texLeft + texWidth * ((int)next - left) / width;
        PUT_CORNER(out, startV + u, startY + x, depth);
        PUT_CORNER(out, endV + nextU, endY + next, depth);
        x = next;
        u = nextU;
    }
    PUT_CORNER(out, startV + u, startY + x, depth);
    PUT_CORNER(out, endV + endU, endY + endX, depth);
}
}
