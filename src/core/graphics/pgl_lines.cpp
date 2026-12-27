#include "core/graphics/pgl.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_state.h"

/* One register of a REGLIST transfer. */
union PglListWrite { unsigned long value; unsigned int word[2]; };
#define PUT_LIST_TAG(cursor, tag, registers) do { \
        (cursor)[0].value = (tag); \
        (cursor)[1].value = (registers); \
        (cursor) += 2; \
    } while (0)
#define PUT_LIST(cursor, data) do { \
        (cursor)->value = (data); \
        ++(cursor); \
    } while (0)
#define PUT_LIST_WORDS(cursor, low, high) do { \
        (cursor)->word[0] = (low); \
        (cursor)->word[1] = (high); \
        ++(cursor); \
    } while (0)
/* A line from one packed REGLIST tag: color, primitive and both ends. */
#define PUT_LINE(out, state, prim, x0, y0, x1, y1) do { \
        PUT_LIST_TAG(out, 0x4400000000008001L, 0x4c01); \
        PUT_LIST_WORDS(out, (state)->color, 0x3f800000); \
        PUT_LIST(out, prim); \
        PUT_LIST_WORDS(out, ((y0) << 16) | ((x0) & 0xffff), (state)->depthFog); \
        PUT_LIST_WORDS(out, ((y1) << 16) | ((x1) & 0xffff), (state)->depthFog); \
    } while (0)

/* Draws an untextured line in the current color, in scissor-relative pixels. */
extern "C" void pglDrawLinei(int x0, int y0, int x1, int y1) {
    PglState *pgl = pglContext();
    int shift = pgl->halfHeight ? 3 : 4;
    __pglFlushVertices();
    int left = pgl->drawBuffer.left + (pgl->scissorX << 4);
    int top = pgl->drawBuffer.top + (pgl->scissorY << 4);
    x0 = left + (x0 << 4);
    y0 = top + (y0 << shift);
    x1 = left + (x1 << 4);
    y1 = top + (y1 << shift);
    unsigned long prim = ((pgl->primitive | 1) & ~GS_PRIM_TME) & 0xffff;
    unsigned int *packet = pgl->packet;
    openPacket(pgl, packet, 3);
    PglListWrite *out = (PglListWrite *)(packet + 4);
    PUT_LINE(out, pgl, prim, x0, y0, x1, y1);
}

/* The same line with fractional ends, to a sixteenth of a pixel. */
extern "C" void drawGrooveSegment(float x0, float y0, float x1, float y1) {
    PglState *pgl = pglContext();
    float scale = 16.0f;
    if (pgl->halfHeight)
        scale = 8.0f;
    __pglFlushVertices();
    int left = pgl->drawBuffer.left;
    int top = pgl->drawBuffer.top;
    int startX = left + (int)(x0 * 16.0f);
    int startY = top + (int)(y0 * scale);
    int endX = left + (int)(x1 * 16.0f);
    int endY = top + (int)(y1 * scale);
    unsigned long prim = ((pgl->primitive | 1) & ~GS_PRIM_TME) & 0xffff;
    startX += pgl->scissorX << 4;
    startY += pgl->scissorY << 4;
    endX += pgl->scissorX << 4;
    endY += pgl->scissorY << 4;
    unsigned int *packet = pgl->packet;
    openPacket(pgl, packet, 3);
    PglListWrite *out = (PglListWrite *)(packet + 4);
    PUT_LINE(out, pgl, prim, startX, startY, endX, endY);
}
