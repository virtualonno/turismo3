#include "core/graphics/pgl.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_state.h"

/* PRIM register: a triangle fan. */
enum { GS_PRIM_TRIANGLE_FAN = 5 };

/* A REGLIST tag: count vertices, each listing size registers. */
#define GIF_REGLIST(count, size) ((count) | 1L << 58 | ((unsigned long)(size) << 60))

extern "C" {
/* Draws a triangle fan at scissor-relative pixel positions. Texels are sampled
   at their centers. Texture coordinates and colors are optional; without
   colors the fan takes the current one. */
void pgluDrawScreenFan(const float *vertices, const float *texCoords,
                       const unsigned int *colors, unsigned int count) {
    PglState *pgl = pglContext();
    unsigned long registers = 0;
    float scale = 16.0f;
    if (pgl->halfHeight)
        scale = 8.0f;
    int size = 0;
    __pglFlushVertices();
    unsigned long prim = (unsigned short)(pgl->primitive | (GS_PRIM_TRIANGLE_FAN | GS_PRIM_IIP | GS_PRIM_FST));
    if (texCoords) {
        prim |= GS_PRIM_TME;
        registers = GS_REG_UV;
        size = 1;
    }
    if (colors) {
        registers = GS_REG_RGBAQ << (size * 4) | registers;
        ++size;
    }
    /* The first two vertices only fill the queue; the rest draw. */
    unsigned long drawn = GS_REG_XYZF2 << (size * 4) | registers;
    registers = GS_REG_XYZF3 << (size * 4) | registers;
    ++size;
    float originX = pgl->scissorX * 16.0f;
    float originY = pgl->scissorY * 16.0f;
    unsigned int left = pgl->drawBuffer.left;
    unsigned int top = pgl->drawBuffer.top;
    int qwc = ((size * (count - 1) + 1) >> 1) + (size + 1) / 2 + 4 + (colors == 0);
    PglState *state = pglContext();
    unsigned int depth = state->depthFog;
    PglRegisterWrite *packet = (PglRegisterWrite *)state->packet;
    openPacket(state, packet, qwc);
    PglRegisterWrite *out = packet + 1;
    /* RGBAQ when the vertices bring no color, then PRIM. */
    PUT_REGISTER(out, colors ? 0x1000000000000001L : 0x1000000000000002L, GS_REG_AD);
    if (!colors)
        PUT_REGISTER_WORDS(out, texCoords ? state->scaledColor : state->color, 0x3f800000, GS_REG_RGBAQ);
    PUT_REGISTER(out, prim, GS_REG_PRIM);
    PUT_REGISTER(out, GIF_REGLIST(2, size), registers);
    /* Vertices are packed into words, so the second tag realigns the cursor. */
    unsigned int *data = (unsigned int *)out;
    for (unsigned int i = 0; i < count; ++i) {
        if (i == 2) {
            out = (PglRegisterWrite *)(((unsigned int)data + 15) & ~15);
            PUT_REGISTER(out, GIF_REGLIST((count - 2) | 0x8000, size), drawn);
            data = (unsigned int *)out;
        }
        if (texCoords) {
            int u = (int)(texCoords[0] * 16.0f + 8.0f);
            int v = (int)(texCoords[1] * 16.0f + 8.0f);
            texCoords += 2;
            *(unsigned long *)data = u | v << 16;
            data += 2;
        }
        if (colors) {
            data[0] = *colors++;
            data[1] = 0x3f800000;
            data += 2;
        }
        int x = left + (int)(originX + vertices[0] * 16.0f);
        int y = top + (int)(originY + vertices[1] * scale);
        vertices += 2;
        data[0] = (x & 0xffff) | y << 16;
        data[1] = depth;
        data += 2;
    }
}
}
