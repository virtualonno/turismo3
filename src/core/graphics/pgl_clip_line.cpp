#include "ps2_hw.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_project.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_vu.h"

#define LOAD_UNALIGNED(out, in) EE_LDL_LDR_MEM(out, *(in))
#define FLOAT_BITS(bits, value) EE_MFC1_REG(bits, value)

#define SELECT_DEPTH_FOG(fog, depth, eye, result) do { \
        if ((depth) <= (eye)) \
            (fog) = 255; \
        else \
            (fog) = (result) >> 32; \
    } while (0)

/* Loads an unaligned model point; its w gets only sign bits and must not be read. */
#define VU_LOAD_POINT(v, point) ({ \
        long z_ = ((const UnalignedPoint *)(point))->z; \
        long xy_ = ((const UnalignedPoint *)(point))->xy; \
        PCPYLD(z_, z_, xy_); \
        VU0_QMTC2_NI(z_, v); \
    })
#define VU_PROJECT(v) VU0_PROJECT_VF(v)
#define VU_TO_VIEWPORT(v) VU0_TO_VIEWPORT_VF(v)
#define VU_TO_GS_FIXED(v) VU0_VFTOI4_XYZW(v, v)
#define VU_LOAD_COLOR(v, color) do { \
        int color_ = (color); \
        EE_PEXTLB_DUP_INPLACE(color_); \
        EE_PEXTLH_DUP_INPLACE(color_); \
        VU0_QMTC2_NI(color_, v); \
    } while (0)

extern "C" void pglSetVertexDepthInt(int depth) { pglSetVertexDepth((float)depth); }

/* Packs a 24-bit depth and an 8-bit fog coefficient as in XYZF2. */
extern "C" void setHudFade(int depth, unsigned int fade) {
    PglState *pgl = pglContext();
    if (depth < 0)
        depth = 0;
    if (depth > 0xffffff)
        depth = 0xffffff;
    if (fade > 255)
        fade = 255;
    pgl->depthFog = (fade << 24) | depth;
}

/* Clips a line to the view volume in place. Returns nonzero when one plane
   excludes both ends. */
extern "C" int pglClipLine(float *start, float *end) {
    for (int plane = 0; plane < 6; ++plane) {
        int startCode = pglClipCode(start), endCode = pglClipCode(end);
        if ((startCode & endCode) || !(startCode | endCode)) return startCode | endCode;
        int outside = startCode | endCode;
        if (outside >> plane & 1) {
            float a, b;
            if (plane & 1) {
                a = start[plane >> 1] + start[3];
                b = end[plane >> 1] + end[3];
            } else {
                a = start[plane >> 1] - start[3];
                b = end[plane >> 1] - end[3];
            }
            float scale = 1.0f / (a - b);
            if (startCode >> plane & 1)
                for (int i = 0; i < 4; ++i) start[i] = (end[i] * a - start[i] * b) * scale;
            else
                for (int i = 0; i < 4; ++i) end[i] = (end[i] * a - start[i] * b) * scale;
        }
    }
    return 0;
}

/* Draws an untextured line between two model points in the current color. */
extern "C" void pglDrawLine(const float *start, const float *end) {
    PglState *pgl = pglContext();
    if (pgl->matrixDirty) pgluUpdateMatrix(pgl);
    VU_LOAD(23, pgl->viewportScale);
    VU_LOAD(22, pgl->viewportOffset);
    VU_LOAD(21, pgl->viewportMin);
    VU_LOAD(20, pgl->viewportMax);
    VU_WAIT();
    VU_LOAD_POINT(1, start);
    VU_LOAD_POINT(2, end);
    VU_TRANSFORM(1, 24, 25, 26, 27, 1, 0);
    VU_TRANSFORM(2, 24, 25, 26, 27, 2, 0);
    VuVector a, b;
    VU_STORE(1, &a);
    VU_STORE(2, &b);
    if (pglClipLine(&b.x, &a.x)) return;
    VU_LOAD(1, &a);
    VU_LOAD(2, &b);
    VU_PROJECT(1);
    VU_PROJECT(2);
    VU_TO_VIEWPORT(1);
    VU_TO_VIEWPORT(2);
    VU_TO_GS_FIXED(1);
    VU_TO_GS_FIXED(2);
    unsigned long prim = ((pgl->primitive | 1) & ~GS_PRIM_TME) & 0xffff;
    VU_LOAD_COLOR(3, pgl->color);
    __pglFlushVertices();
    unsigned int *packet = pgl->packet;
    openPacket(pgl, packet, 4);
    /* A packed tag for one loop: the color, then both ends as XYZF2. */
    unsigned int *out = packet + 4;
    out[0] = 0x8001;
    out[1] = 0x30004000 | prim << 15;
    out[2] = 0x441;
    out[3] = 0;
    VU_STORE(3, out + 4);
    VU_STORE(1, out + 8);
    VU_STORE(2, out + 12);
}

extern "C" void pglDrawLine3f(float x, float y, float z, float u, float v, float w) {
    float a[3] = {x, y, z};
    float b[3] = {u, v, w};
    pglDrawLine(a, b);
}

extern "C" void pglSetVertexMask(PglState *state, unsigned int mask) {
    unsigned long *packet = (unsigned long *)state->packet;
    packet[0] = DMA_CNT;
    packet[1] = ((unsigned long)mask << 32) | VIF_STMASK;
    state->packet = (unsigned int *)(packet + 2);
    state->stripTag = mask;
}

/* Returns the clip planes that exclude a homogeneous vertex. */
extern "C" int pglClipCode(const float *vertex) {
    const UnalignedVector *source = (const UnalignedVector *)vertex;
    long xy, zw;
    LOAD_UNALIGNED(xy, source);
    LOAD_UNALIGNED(zw, (const UnalignedVector *)(vertex + 2));
    VuVector copy;
    unsigned int flags;
    PCPYLD(zw, zw, xy);
    VU0_QMTC2_NI(zw, 1);
    VU0_VCLIPW_XYZW(1);
    VU_STORE(1, &copy);
    VU_WAIT();
    VU_WAIT();
    VU_WAIT();
    int w = *(int *)&copy.w;
    VU_WAIT();
    flags = vu0_cfc2_clip();
    CORRECT_CLIP_FLAGS(flags, w);
    return flags;
}
