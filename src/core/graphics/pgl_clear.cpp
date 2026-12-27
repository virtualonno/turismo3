#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_buffer.h"

#define SET_VERTEX(vertex, xy, z) do { \
        PglSpriteVertex *place = (vertex); \
        place->position = (xy); \
        place->depth = (z); \
    } while (0)

/* A sprite's two corners share one quadword. */
#define PUT_SPRITE(cursor, from, to, z) do { \
        PglSpriteVertex *first = (PglSpriteVertex *)(cursor); \
        PglSpriteVertex *second = first + 1; \
        SET_VERTEX(first, from, z); \
        SET_VERTEX(second, to, z); \
        (cursor)++; \
    } while (0)

extern "C" void pglClearColor4f(float red, float green, float blue, float alpha) {
    PglState *pgl = pglContext();
    pgl->clearColor = pglPackColor(red, green, blue, alpha, 255.0f);
}

extern "C" void pglClearColor(unsigned int color) {
    PglState *pgl = pglContext();
    pgl->clearColor = color;
}

extern "C" void pglClearDepth(float depth) {
    PglState *pgl = pglContext();
    pgl->clearDepth = clamp(1.0f - depth, 0.0f, 1.0f);
}

/* Covers a buffer with sprites 64 pixels wide, under the given TEST value. */
extern "C" void pglFillBuffer(PglState *state, unsigned long test, unsigned int color,
                   unsigned int depth, const PglBuffer *buffer) {
    unsigned int *tag = state->packet;
    PglRegisterWrite *packet = (PglRegisterWrite *)(tag + 4);
    PglRegisterWrite *out = packet;
    unsigned int payload = (unsigned int)out;
    PUT_REGISTER(out, 0x1000000000000004L, GS_REG_AD);
    PUT_REGISTER(out, test, GS_REG_TEST_1);
    PUT_REGISTER(out, (*(unsigned long *)&state->zbuf & ~(1L << 32)) | ((unsigned long)state->depthMask << 32),
                 GS_REG_ZBUF_1);
    PUT_REGISTER(out, GS_PRIM_SPRITE, GS_REG_PRIM);
    PUT_REGISTER_WORDS(out, color, 0x3f800000, GS_REG_RGBAQ);
    unsigned int start = *(const unsigned int *)&buffer->left;
    unsigned int end = (buffer->left + 1024) | (buffer->bottom << 16);
    PglRegisterWrite *list = out++;
    unsigned int limit = buffer->right;
    do {
        PUT_SPRITE(out, start, end, depth);
        start += 1024;
        end += 1024;
    } while ((unsigned short)start < limit);
    openPacket(state, tag, ((unsigned int)out - payload) >> 4);
    int strips = (((unsigned int)out - (unsigned int)list) >> 4) - 1;
    /* A list of XYZ3 and XYZ2 pairs. */
    SET_REGISTER(list, (unsigned long)(unsigned int)(strips | 0x8000) | (0x9000L << 46), 0x5d);
    state->dirty |= DIRTY_CONTEXT1(DIRTY_TEST | DIRTY_ZBUF);
}

/* Clears color (1), depth (2) and the accumulation buffer (4). A depth-only
   clear fails the alpha test everywhere and lets just the depth through. */
extern "C" void setHudDrawMode(int mask) {
    PglState *pgl = pglContext();
    if (!mask)
        return;
    __pglFlushVertices();
    if (mask & 3) {
        int depth = (int)(pgl->clearDepth * pgl->depthScale);
        unsigned long test;
        if ((mask & 1) == 0)
            test = 0x32001;
        else
            test = (mask & 2) ? 0x30000 : 0;
        pglFillBuffer(pgl, test, pgl->clearColor, depth, &pgl->drawBuffer);
    }
    if (mask & 4) {
        pglTargetAccum(pgl);
        pglFillBuffer(pgl, 0, pgl->clearAccum, 0, &pgl->readBuffer);
    }
}
