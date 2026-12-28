#include "ps2_hw.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_vu.h"

/* Vertex data either comes from the caller or is generated into scratch space
   taken from the top of the packet buffer. */
#define ALLOCATE_VERTICES(state, bytes) ((state)->limit -= (bytes))

extern "C" {
void *__pglShading(PglState *state, const float *vertices, const float *normals,
                   const void *colors, int count);

void *pglGenerateColors(PglState *state, const float *vertices, const float *normals,
                        const void *colors, int count) {
    void *out = (void *)ALLOCATE_VERTICES(state, ((count + 3) >> 2) << 4);
    state->colorCallback(out, vertices, normals, colors, count);
    return out;
}

void *pglGenerateTexCoords(PglState *state, const float *vertices, const float *normals,
                           const float *texCoords, int count) {
    void *out = (void *)ALLOCATE_VERTICES(state, ((count + 1) >> 1) << 4);
    state->texCoordCallback(0, 0, 0, 0, 0);
    state->texCoordCallback(out, vertices, normals, texCoords, count);
    return out;
}

/* Moves a doubleword, here a pair of floats, to or from the low half of a VU0
   register. */
#define VU_SET_LOW(v, value) do { \
        VU0_QMTC2_NI(value, v); \
    } while (0)
#define VU_GET_LOW(value, v) do { \
        VU0_QMFC2_NI(value, v); \
    } while (0)

/* Applies the texture matrix to a strip's coordinates, each a point whose z is
   zero and whose w is one. */
void *pglTransformTexCoords(PglState *state, const unsigned long *texCoords, int count) {
    unsigned long *out = (unsigned long *)ALLOCATE_VERTICES(state, ((count + 1) >> 1) << 4);
    void *const transformed = out;
    VU_FETCH_MATRIX(state, PGL_TEXCOORD, VU_TEXTURE);
    int remaining;
    while ((remaining = count--) != 0) {
        unsigned long st = *texCoords;
        VU_SET_LOW(1, st);
        VU0_VMOVE_ZW(1, 0);
        VU_TRANSFORM(1, 20, 21, 22, 23, 1, 1);
        VU_GET_LOW(st, 1);
        *out = st;
        ++texCoords;
        ++out;
    }
    return transformed;
}

/* Textured geometry modulates by color, so full intensity is 128 there. */
void *pglShadeStrip(PglState *state, const float *vertices, const float *normals,
                    const void *colors, const void *texCoords, int count) {
    if (texCoords)
        state->colorScale = 128.0f;
    else
        state->colorScale = 255.0f;
    if (state->lightDirty & LIGHT_LIST)
        pglUpdateLightList(state);
    if (state->lightDirty & LIGHT_VECTORS)
        pglUpdateLightVectors(state);
    if (state->lightDirty & LIGHT_COLORS)
        pglUpdateLightColors(state);
    return __pglShading(state, vertices, normals, colors, count);
}

/* A masked UNPACK V4-32 takes every component of every vertex from the row. */
#define VIF_UNPACK_ROW(count) \
    (VIF_UNPACK_QUADWORDS | VIF_UNPACK_MASKED | 128 | (count) << 16)

struct PglColorPacket {
    unsigned int dmaTag;
    unsigned int dmaAddr;
    unsigned int stcycl;
    unsigned int strow;
    u_long128 rowColor;
    unsigned int stmask;
    unsigned int maskValue;
    unsigned int unpack;
    unsigned int restoreStcycl;
};

void pglUploadColor(PglState *state, int count, int scaled) {
    PglColorPacket *packet = reinterpret_cast<PglColorPacket *>(state->packet);
    unsigned int color = scaled ? state->scaledColor : state->color;
    packet->dmaTag = DMA_CNT | 2;
    packet->dmaAddr = 0;
    packet->stcycl = VIF_STCYCL | 0x400;
    packet->strow = VIF_STROW;
    u_long128 rgba;
    EE_PEXTLB_ZERO(rgba, color);
    EE_PEXTLH_ZERO(rgba, rgba);
    packet->rowColor = rgba;
    packet->stmask = VIF_STMASK;
    packet->maskValue = STMASK_ROW;
    packet->unpack = VIF_UNPACK_ROW(count);
    packet->restoreStcycl = VIF_STCYCL | 0x404;
    state->packet = reinterpret_cast<unsigned int *>(packet + 1);
    state->stripTag = STMASK_ROW;
}

void pglSendColors(PglState *state, const void *colors, int count) {
    count = (count + 3) & ~3;
    unsigned int *packet = state->packet;
    packet[0] = DMA_REF | (count >> 2);
    packet[1] = (unsigned int)colors & 0x0fffffff;
    packet[2] = 0;
    packet[3] = VIF_UNPACK_COLORS | (count << 16);
    state->packet = packet + 4;
}

void pglSendTexCoords(PglState *state, const void *texCoords, int count) {
    if (state->stripTag != (int)STMASK_VERTEX)
        pglSetVertexMask(state, STMASK_VERTEX);
    count = (count + 1) & ~1;
    unsigned int *packet = state->packet;
    packet[0] = DMA_REF | (count >> 1);
    packet[1] = (unsigned int)texCoords & 0x0fffffff;
    packet[2] = 0;
    packet[3] = VIF_UNPACK_TEXCOORDS | (count << 16);
    state->packet = packet + 4;
}

/* Draws one strip that fits a VU1 buffer: generates the attributes the state
   asks for, references the arrays from the packet and starts the program. */
void pglDrawStripBody(float *vertices, void *normals, void *colors, void *texCoords, int count) {
    PglState *state = pglContext();
    if (count > 64)
        return;
    int program = state->program;
    if (!program)
        return;
    state->vertexCount += count;
    state->triangleCount += count - 2;
    ++state->stripCount;
    if (state->matrixDirty)
        pgluUpdateMatrix(state);
    if (state->texCoordGeneration && state->texCoordCallback)
        texCoords = pglGenerateTexCoords(state, vertices, (float *)normals, (float *)texCoords, count);
    if (state->textureMatrix)
        texCoords = pglTransformTexCoords(state, (unsigned long *)texCoords, count);
    if (state->lightDirty & LIGHT_ENABLED)
        colors = pglShadeStrip(state, vertices, (float *)normals, colors, texCoords, count);
    if (state->colorGeneration && state->colorCallback)
        colors = pglGenerateColors(state, vertices, (float *)normals, colors, count);
    unsigned int primitive = state->primitive | GS_PRIM_TRIANGLE_STRIP;
    if (texCoords)
        primitive |= GS_PRIM_TME;
    else
        primitive &= ~(unsigned int)GS_PRIM_TME;
    {
        unsigned int *packet = state->packet;
        packet[0] = DMA_CNT | 1;
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = VIF_UNPACK_GIF_TAG;
        packet[4] = count | GIF_EOP;
        packet[5] = GIF_THREE_REGISTERS(primitive);
        packet[6] = GIF_STRIP_REGISTERS;
        packet[7] = 0;
        state->packet = packet + 8;
    }
    {
        int slots = (count + 3) & ~3;
        unsigned int *packet = state->packet;
        packet[0] = DMA_REF | (slots * 3 >> 2);
        packet[1] = (unsigned int)vertices & 0x0fffffff;
        packet[2] = 0;
        packet[3] = VIF_UNPACK_POSITIONS | (slots << 16);
        state->packet = packet + 4;
    }
    /* One strip, then the vertices its triangles expand to. */
    {
        unsigned int *packet = state->packet;
        packet[0] = DMA_CNT;
        packet[1] = 0;
        packet[2] = VIF_UNPACK_LENGTHS | 2 << 16;
        packet[3] = ((count - 2) * 3) << 8 | 1;
        state->packet = packet + 4;
    }
    if (texCoords)
        pglSendTexCoords(state, texCoords, count);
    if (colors)
        pglSendColors(state, colors, count);
    else
        pglUploadColor(state, count, (int)texCoords);
    if (!state->depthValid) {
        pglEmitMatrixAndViewport(state, 193);
        --program;
        state->depthValid = 1;
    }
    if (state->dirty & state->enabled) {
        pglEmitDirtyRegisters(state, 217);
        program -= 5;
    }
    unsigned int *packet = state->packet;
    packet[0] = DMA_CNT;
    packet[1] = 0;
    packet[2] = VIF_MSCAL | program;
    packet[3] = 0;
    state->packet = packet + 4;
}
}
