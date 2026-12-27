#include "ps2_hw.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_project.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_reflection.h"
#include "core/graphics/pgl_vu.h"

float reflectionShift = 0.0f;
float reflectionScaleS = 4.0f;
float reflectionScaleT = 0.25f;

/* Multiplies the matrix in vf24-vf27 by the model view in its slot. */
#define COMPOSE_WITH_MODELVIEW() ({ \
        VU_READ_SLOT(VU_MODELVIEW, 1, 2, 3, 4); \
        VU_TRANSFORM(1, 24, 25, 26, 27, 1, 1); \
        VU_TRANSFORM(2, 24, 25, 26, 27, 2, 2); \
        VU_TRANSFORM(3, 24, 25, 26, 27, 3, 3); \
        VU_TRANSFORM(27, 24, 25, 26, 27, 4, 4); \
        VU0_COMPOSE_MV_FINISH(); \
    })

#define LOAD_UNALIGNED(out, in) EE_LDL_LDR_MEM(out, *(in))

#define FLOAT_BITS(bits, value) EE_MFC1_REG(bits, value)

/* Leaves the product of projection and model view in vf24-vf27, whichever of
   them is current. A microprogram composes them while the model view is. */
extern "C" void pgluUpdateMatrix(PglState *state) {
    VU_WAIT();
    switch (state->matrixMode) {
    case 0:
        VU0_VCALLMS_120();
        break;
    case 1:
        VU_COPY_CURRENT(24, 25, 26, 27);
        COMPOSE_WITH_MODELVIEW();
        break;
    case 2:
        VU_LOAD_SLOT(VU_PROJECTION, 24, 25, 26, 27);
        COMPOSE_WITH_MODELVIEW();
        break;
    }
    if (state->normalScale) {
        VU_WAIT();
        VU_LOAD(1, state->scale);
        VU0_VMULX_XYZW(24, 24, 1);
        VU0_VMULY_XYZW(25, 25, 1);
        VU0_VMULZ_XYZW(26, 26, 1);
    }
    state->matrixDirty = 0;
    state->depthValid = 0;
    state->lightDirty |= 2;
}

#ifndef EE_UINT128_TYPEDEF
#define EE_UINT128_TYPEDEF
typedef unsigned int uint128_t __attribute__((mode(TI)));
#endif

#define PACKET_STORE_QWORD(dst, src) do { (dst) = (src); } while (0)
#define PACKET_WRITE_GIF_TAG(pkt, loops) do { \
        unsigned long gifTag = (unsigned long)(loops) | 0x8000; \
        gifTag |= 0x1000000000000000UL; \
        ((unsigned long *)(pkt))[2] = gifTag; \
        ((unsigned long *)(pkt))[3] = 14; \
    } while (0)

extern "C" void pglEmitMatrixAndViewport(PglState *state, unsigned int vifCode) {
    unsigned int *packet = state->packet;

    vifCode |= 0x6c08c000;
    packet[3] = vifCode;
    packet[0] = 0x10000008;
    packet[1] = 0;
    packet[2] = 0;
    VU0_SQC2_MATRIX24_TO_PACKET(packet);
    PACKET_STORE_QWORD(((uint128_t *)packet)[5], ((uint128_t *)state->viewportScale)[0]);
    state->packet = packet + 36;
    PACKET_STORE_QWORD(((uint128_t *)packet)[6], ((uint128_t *)state->viewportScale)[1]);
    ((uint128_t *)packet)[7] = ((uint128_t *)state->viewportScale)[2];
    ((uint128_t *)packet)[8] = ((uint128_t *)state->viewportScale)[3];
}

extern "C" void pglEmitDirtyRegisters(PglState *state, unsigned int vifCode) {
    unsigned int *packet = state->packet;
    int loops;
    int qwordCount;
    int size;

    loops = pglFlushDirtyRegisters(state, (PglRegisterWrite *)(packet + 8));
    qwordCount = loops + 1;
    vifCode |= 0x6c00c000;
    packet[3] = (qwordCount << 16) | vifCode;
    packet[0] = qwordCount | 0x10000000;
    packet[1] = 0;
    packet[2] = 0;
    PACKET_WRITE_GIF_TAG(packet, loops);
    size = (loops << 4) + 32;
    packet = (unsigned int *)((unsigned char *)packet + size);
    state->packet = packet;
}

#undef FLOAT_BITS
/* Vectors go to VU1 with one UNPACK V4-32 at its double-buffered address. */
#define VIF_UNPACK_VECTORS(count) (0x6c00c0c9 | (count) << 16)
#define OPEN_UPLOAD(packet, count) ({ \
        (packet)[0] = DMA_CNT | (count); \
        (packet)[1] = 0; \
        (packet)[2] = 0; \
        (packet)[3] = VIF_UNPACK_VECTORS(count); \
    })
#define FLOAT_BITS(value) (*(unsigned int *)&(value))

/* Fills a vector with the color scale and, in w, the alpha scale. */
#define LOAD_COLOR_SCALE(v, state) do { \
        unsigned long rgb = FLOAT_BITS((state)->colorScale); \
        unsigned long alpha = FLOAT_BITS((state)->alphaScale); \
        unsigned long low = (rgb << 32) | rgb, high = (alpha << 32) | rgb; \
        u_long128 scale; \
        PCPYLD(scale, high, low); \
        VU0_QMTC2_I(scale, v); \
    } while (0)

/* Lit colors saturate at 255.0f, given here as raw bits; w holds the alpha scale. */
#define LOAD_COLOR_LIMIT(v, state) ({ \
        unsigned long limit; \
        do { limit = 0x437f0000; } while (0); \
        do { \
            unsigned long alpha = FLOAT_BITS((state)->alphaScale); \
            unsigned long high = (alpha << 32) | limit, low = 0x437f0000437f0000L; \
            u_long128 vector; \
            PCPYLD(vector, high, low); \
            VU0_QMTC2_I(vector, v); \
        } while (0); \
    })
#undef VU_SCALE
#define VU_SCALE(v, scale) VU0_VMUL_XYZW(v, v, scale)

/* The first two columns of a row, enough for two lights. */
#define ROW_PAIR(row) (*(unsigned long *)(row))
#define STORE_ROW_PAIRS(row, first, second) do { \
        ROW_PAIR(row) = (first); \
        ROW_PAIR((row) + 2) = (second); \
    } while (0)

extern "C" void pglUploadDiffuseLights(PglState *state) {
    LOAD_COLOR_SCALE(10, state);
    VU_LOAD(1, state->lightRows[0]); VU_LOAD(2, state->lightRows[1]);
    VU_LOAD(3, state->lightRows[2]);
    VU_LOAD(4, state->lightAmbient);
    VU_LOAD(5, state->lightDiffuse[0]); VU_LOAD(6, state->lightDiffuse[1]);
    VU_LOAD(7, state->lightDiffuse[2]); VU_LOAD(8, state->lightDiffuse[3]);
    LOAD_COLOR_LIMIT(9, state);
    VU_SCALE(4, 10); VU_SCALE(5, 10); VU_SCALE(6, 10); VU_SCALE(7, 10); VU_SCALE(8, 10);
    unsigned int *packet = state->packet;
    OPEN_UPLOAD(packet, 9);
    VU_STORE(1, packet + 4); VU_STORE(2, packet + 8); VU_STORE(3, packet + 12);
    VU_STORE(4, packet + 16); VU_STORE(5, packet + 20);
    VU_STORE(6, packet + 24); VU_STORE(7, packet + 28); VU_STORE(8, packet + 32);
    VU_STORE(9, packet + 36);
    state->packet = packet + 40;
    state->lightProgram = 389;
}

extern "C" void pglUploadAllLights(PglState *state) {
    LOAD_COLOR_SCALE(17, state);
    VU_LOAD(1, state->lightRows[0]); VU_LOAD(2, state->lightRows[1]);
    VU_LOAD(3, state->lightRows[2]);
    VU_LOAD(4, state->lightAmbient);
    VU_LOAD(5, state->lightDiffuse[0]); VU_LOAD(6, state->lightDiffuse[1]);
    VU_LOAD(7, state->lightDiffuse[2]); VU_LOAD(8, state->lightDiffuse[3]);
    VU_LOAD(9, state->halfRows[0]); VU_LOAD(10, state->halfRows[1]);
    VU_LOAD(11, state->halfRows[2]);
    VU_LOAD(12, state->lightSpecular[0]); VU_LOAD(13, state->lightSpecular[1]);
    VU_LOAD(14, state->lightSpecular[2]); VU_LOAD(15, state->lightSpecular[3]);
    VU_SCALE(4, 17); VU_SCALE(5, 17); VU_SCALE(6, 17); VU_SCALE(7, 17); VU_SCALE(8, 17);
    VU_SCALE(12, 17); VU_SCALE(13, 17); VU_SCALE(14, 17); VU_SCALE(15, 17);
    LOAD_COLOR_LIMIT(16, state);
    unsigned int *packet = state->packet;
    OPEN_UPLOAD(packet, 16);
    VU_STORE(1, packet + 4); VU_STORE(2, packet + 8); VU_STORE(3, packet + 12);
    VU_STORE(4, packet + 16); VU_STORE(5, packet + 20);
    VU_STORE(6, packet + 24); VU_STORE(7, packet + 28); VU_STORE(8, packet + 32);
    VU_STORE(9, packet + 36); VU_STORE(10, packet + 40);
    VU_STORE(11, packet + 44); VU_STORE(12, packet + 48); VU_STORE(13, packet + 52);
    VU_STORE(14, packet + 56); VU_STORE(15, packet + 60); VU_STORE(16, packet + 64);
    state->packet = packet + 68;
    float shininess = state->materials[0].shininess;
    if (shininess < 6.0f) state->lightProgram = 222;
    else if (shininess < 12.0f) state->lightProgram = 277;
    else state->lightProgram = 332;
}

extern "C" void pglUploadSpecularLights(PglState *state) {
    LOAD_COLOR_SCALE(9, state);
    unsigned long direction0 = ROW_PAIR(state->lightRows[0]);
    unsigned long direction1 = ROW_PAIR(state->lightRows[1]);
    unsigned long direction2 = ROW_PAIR(state->lightRows[2]);
    VU_LOAD(1, state->lightAmbient); VU_LOAD(2, state->lightDiffuse[0]);
    VU_LOAD(3, state->lightDiffuse[1]);
    unsigned long half0 = ROW_PAIR(state->halfRows[0]);
    unsigned long half1 = ROW_PAIR(state->halfRows[1]);
    unsigned long half2 = ROW_PAIR(state->halfRows[2]);
    VU_LOAD(4, state->lightSpecular[0]); VU_LOAD(5, state->lightSpecular[1]);
    VU_SCALE(1, 9); VU_SCALE(2, 9); VU_SCALE(3, 9); VU_SCALE(4, 9); VU_SCALE(5, 9);
    LOAD_COLOR_LIMIT(6, state);
    unsigned int *packet = state->packet;
    OPEN_UPLOAD(packet, 9);
    STORE_ROW_PAIRS(packet + 4, direction0, half0);
    STORE_ROW_PAIRS(packet + 8, direction1, half1);
    STORE_ROW_PAIRS(packet + 12, direction2, half2);
    VU_STORE(1, packet + 16); VU_STORE(2, packet + 20); VU_STORE(3, packet + 24);
    VU_STORE(4, packet + 28); VU_STORE(5, packet + 32); VU_STORE(6, packet + 36);
    state->packet = packet + 40;
    float shininess = state->materials[0].shininess;
    if (shininess < 6.0f) state->lightProgram = 87;
    else if (shininess < 12.0f) state->lightProgram = 130;
    else state->lightProgram = 175;
}

extern "C" void pglUploadSpecularLight(PglState *state);
extern "C" void pglUpdateLightList(PglState *state);
extern "C" void pglUpdateLightVectors(PglState *state);
extern "C" void pglUpdateLightColors(PglState *state);

/* Refreshes stale light data, then uploads what the enabled lights need. */
extern "C" void pglUpdateLighting(PglState *state) {
    if (state->lightDirty & LIGHT_LIST) pglUpdateLightList(state);
    if (state->lightDirty & LIGHT_VECTORS) pglUpdateLightVectors(state);
    if (state->lightDirty & LIGHT_COLORS) pglUpdateLightColors(state);
    if ((state->lightDirty & LIGHT_HIGHLIGHTS) != LIGHT_HIGHLIGHTS) {
        pglUploadDiffuseLights(state);
    } else if (state->lightDirty & LIGHT_LOCAL_VIEWER) {
        if (state->lightSlotCount < 2) pglUploadSpecularLight(state);
        else state->lightProgram = 78;
    } else if (state->lightSlotCount < 3) {
        pglUploadSpecularLights(state);
    } else {
        pglUploadAllLights(state);
    }
}

/* Transposes the rotation in vf20-vf22 into three other registers. */
#define VU_TRANSPOSE_VIEW(a, b, c) VU0_TRANSPOSE_VIEW_20_22(a, b, c)

/* Undoes the model scale in the rows of the inverse matrix. */
#define UNSCALE_INVERSE(state) do { \
        VU_WAIT(); \
        VU_LOAD(1, (state)->scale); \
        VU0_VDIV_X(1); \
        VU0_VMOVE_XYZW(2, 0); \
        vu0_vwaitq(); \
        VU0_VADDQ_X(2, 0); \
        VU0_VDIV_Y(1); \
        vu0_vwaitq(); \
        VU0_VADDQ_Y(2, 0); \
        VU0_VDIV_Z(1); \
        vu0_vwaitq(); \
        VU0_VADDQ_Z(2, 0); \
        VU_SCALE(20, 2); \
        VU_SCALE(21, 2); \
        VU_SCALE(22, 2); \
    } while (0)

/* A light with no w is only a direction, so its halfway vector is constant. */
#define PLACE_DIRECTIONAL_LIGHT(light) do { \
        VU_LOAD(2, (light)->position); \
        VU_TRANSFORM(2, 20, 21, 22, 23, 2, 2); \
        VU_NORMALIZE(2); \
        VU_STORE(2, (light)->modelPosition); \
        VU0_VSUB_XYZW(2, 2, 4); \
        VU_NORMALIZE(2); \
        VU_STORE(2, (light)->halfVector); \
    } while (0)
#define PLACE_LOCAL_LIGHT(light) do { \
        VU_LOAD(2, (light)->position); \
        VU_TRANSFORM(2, 20, 21, 22, 23, 2, 2); \
        VU_STORE(2, (light)->modelPosition); \
        VU_LOAD(2, (light)->direction); \
        VU_TRANSFORM(2, 20, 21, 22, 23, 2, 2); \
        VU_NORMALIZE(2); \
        VU_STORE(2, (light)->modelDirection); \
    } while (0)


/* Sends the eye position, from which VU1 derives each vertex's halfway vector. */
extern "C" void pglUploadSpecularLight(PglState *state) {
    if (state->lightDirty & 1) pglUpdateLightList(state);
    if (state->lightDirty & 2) pglUpdateLightVectors(state);
    if (state->lightDirty & 4) pglUpdateLightColors(state);
    LOAD_COLOR_SCALE(10, state);
    VU_LOAD(5, state->lightSpecular[0]); VU_LOAD(6, state->lightSpecular[1]);
    VU_LOAD(1, state->lightRows[0]); VU_LOAD(2, state->lightRows[1]);
    VU_LOAD(3, state->lightRows[2]); VU_LOAD(4, state->eyePosition);
    VU_SCALE(5, 10); VU_SCALE(6, 10);
    unsigned int *packet = state->packet;
    OPEN_UPLOAD(packet, 6);
    VU_STORE(1, packet + 4); VU_STORE(2, packet + 8); VU_STORE(3, packet + 12);
    VU_STORE(4, packet + 16); VU_STORE(5, packet + 20); VU_STORE(6, packet + 24);
    state->packet = packet + 28;
    float shininess = state->materials[0].shininess;
    state->lightProgram = shininess < 6.0f ? 429 : !(shininess < 12.0f) ? 538 : 481;
}

/* Links the enabled lights and gives the first four directional ones a slot. */
extern "C" void pglUpdateLightList(PglState *state) {
    int slots = 0;
    signed char dirty = state->lightDirty;
    state->activeLights = 0;
    state->activeLightCount = 0;
    dirty |= 7;
    dirty &= ~0x31;
    PglLight *light = state->lights;
    for (int i = 0; i < 8; ++i, ++light) {
        light->slot = -1;
        if (light->enabled) {
            unsigned char diffuse = (FLOAT_BITS(light->diffuse[0]) | FLOAT_BITS(light->diffuse[1])
                | FLOAT_BITS(light->diffuse[2])) != 0;
            unsigned char specular = (FLOAT_BITS(light->specular[0]) | FLOAT_BITS(light->specular[1])
                | FLOAT_BITS(light->specular[2])) != 0;
            light->next = state->activeLights;
            state->activeLights = light;
            ++state->activeLightCount;
            int directional = light->position[3] == 0.0f;
            if (!directional && (diffuse || specular)) dirty |= 0x20;
            if (specular) dirty |= 0x10;
            if (slots < 4 && (diffuse || specular) && directional)
                light->slot = slots++;
        }
    }
    state->lightSlotCount = slots;
    state->lightDirty = dirty;
}

/* Turns the active lights into model space and spreads them over the rows. */
extern "C" void pglUpdateLightVectors(PglState *state) {
    state->lightDirty &= ~2;
    VU_FETCH_MATRIX(state, 0, VU_MODELVIEW);
    u_long128 zero = 0;
    *(u_long128 *)state->lightRows[0] = zero;
    *(u_long128 *)state->lightRows[1] = zero;
    *(u_long128 *)state->lightRows[2] = zero;
    *(u_long128 *)state->halfRows[0] = zero;
    *(u_long128 *)state->halfRows[1] = zero;
    *(u_long128 *)state->halfRows[2] = zero;
    VU_INVERT_RIGID();
    if (state->normalScale)
        UNSCALE_INVERSE(state);
    VU_LOAD(2, state->lightModel);
    VU0_VSUB_XYW(4, 0, 0);
    VU0_VSUBW_Z(4, 0, 0);
    VU_TRANSFORM(2, 20, 21, 22, 23, 2, 2);
    VU_ROTATE(4, 20, 21, 22, 4);
    VU_STORE(2, state->eyePosition); VU_STORE(2, state->lightEye);
    VU_NORMALIZE(4);
    VU_STORE(4, state->eyeDirection);
    for (PglLight *light = state->activeLights; light; light = (PglLight *)light->next) {
        if (light->position[3] == 0.0f)
            PLACE_DIRECTIONAL_LIGHT(light);
        else
            PLACE_LOCAL_LIGHT(light);
        int slot = light->slot;
        if (slot >= 0) {
            state->lightRows[0][slot] = light->modelPosition[0];
            state->lightRows[1][slot] = light->modelPosition[1];
            state->lightRows[2][slot] = light->modelPosition[2];
            state->halfRows[0][slot] = light->halfVector[0];
            state->halfRows[1][slot] = light->halfVector[1];
            state->halfRows[2][slot] = light->halfVector[2];
        }
    }
}

/* Multiplies the lights by the material and notes whether it has a specular color. */
extern "C" void pglUpdateLightColors(PglState *state) {
    state->lightDirty &= ~4;
    if (FLOAT_BITS(state->materials[0].specular[0])
        | FLOAT_BITS(state->materials[0].specular[1])
        | FLOAT_BITS(state->materials[0].specular[2]))
        state->lightDirty |= 8;
    else
        state->lightDirty &= ~8;
    VU_WAIT();
    VU_LOAD(1, state->globalAmbient); VU_LOAD(2, state->materials[0].emission);
    VU_LOAD(3, state->materials[0].ambient); VU_LOAD(4, state->materials[0].diffuse);
    VU_LOAD(5, state->materials[0].specular);
    VU0_VMULAW_XYZW(2, 0);
    VU0_VMADDA_XYZW(1, 3);
    for (PglLight *light = state->activeLights; light; light = (PglLight *)light->next) {
        VU_LOAD(6, light->diffuse); VU_LOAD(7, light->specular); VU_LOAD(8, light->ambient);
        VU0_VMUL_XYZW(6, 6, 4);
        VU0_VMUL_XYZW(7, 7, 5);
        VU0_VMADDA_XYZW(8, 3);
        int slot = light->slot;
        if (slot >= 0) {
            VU_STORE(6, state->lightDiffuse[slot]);
            VU_STORE(7, state->lightSpecular[slot]);
        }
        VU_STORE(6, light->litDiffuse); VU_STORE(7, light->litSpecular);
    }
    VU0_VMADDX_XYZW(1, 0, 0);
    VU_STORE(1, state->lightAmbient);
}

extern "C" void pglUploadPlane(PglState *state) {
    VU_LOAD(1, state->plane);
    LOAD_COLOR_LIMIT(2, state);
    VU_LOAD(3, state->tint);
    unsigned int *packet = state->packet;
    OPEN_UPLOAD(packet, 3);
    VU_STORE(1, packet + 4); VU_STORE(2, packet + 8); VU_STORE(3, packet + 12);
    state->packet = packet + 16;
    state->lightProgram = 731;
}

extern "C" void pglUploadTextureProjection(PglState *state) {
    unsigned int *packet = state->packet;
    OPEN_UPLOAD(packet, 6);
    VU_WAIT();
    VU_LOAD(5, state->materialScale[1]); VU_LOAD(6, state->materialBias);
    VU_LOAD(7, state->materialScale[0]);
    VU_LOAD(1, state->textureProjection[0]); VU_LOAD(2, state->textureProjection[1]);
    VU_LOAD(3, state->textureProjection[2]); VU_LOAD(4, state->textureProjection[3]);
    VU_SCALE(5, 7); VU_SCALE(6, 7);
    VU_STORE(1, packet + 4); VU_STORE(2, packet + 8); VU_STORE(3, packet + 12);
    VU_STORE(4, packet + 16); VU_STORE(5, packet + 20); VU_STORE(6, packet + 24);
    state->packet = packet + 28;
    state->lightProgram = 599;
}

/* Composes the matrix that projects model positions into texture space: the
   inverse of the rotation about the eye, then the texture transform. */
extern "C" void pglUpdateTextureProjection(PglState *state) {
    VU_WAIT();
    VU_FETCH_MATRIX(state, 0, VU_MODELVIEW);
    VU0_VSUB_XYZ(4, 0, 23);
    VU_TRANSPOSE_VIEW(1, 2, 3);
    VU0_VMULAX_XYZ(1, 4);
    VU0_VMADDAY_XYZ(2, 4);
    VU0_VMADDZ_XYZ(4, 3, 4);
    VU_TRANSFORM(23, 1, 2, 3, 4, 0, 0);
    if (state->normalScale) {
        VU_LOAD(1, state->scale);
        VU0_VDIV_X(1);
        vu0_vwaitq();
        VU0_VMULQ_X(23, 23);
        VU0_VDIV_Y(1);
        vu0_vwaitq();
        VU0_VMULQ_Y(23, 23);
        VU0_VDIV_Z(1);
        vu0_vwaitq();
        VU0_VMULQ_Z(23, 23);
    }
    if (state->option20) {
        VU_LOAD(1, state->textureTransform); VU_LOAD(2, state->textureTransform + 4);
        VU_LOAD(3, state->textureTransform + 8);
        VU_ROTATE(20, 1, 2, 3, 20); VU_ROTATE(21, 1, 2, 3, 21); VU_ROTATE(22, 1, 2, 3, 22);
    }
    VU_STORE(20, state->textureProjection[0]); VU_STORE(21, state->textureProjection[1]);
    VU_STORE(22, state->textureProjection[2]); VU_STORE(23, state->textureProjection[3]);
}

/* Turns the environment axes into model space for the next upload. */
#define COPY_VECTOR(to, from) \
    (to)[0] = (from)[0]; (to)[1] = (from)[1]; (to)[2] = (from)[2]; (to)[3] = (from)[3]

extern "C" void pglSetModelScale(int factor, const float *value) {
    PglState *pgl = pglContext();
    switch ((unsigned int)factor) {
    case PGL_MODEL_FADE: COPY_VECTOR(pgl->materialScale[0], value); break;
    case PGL_MODEL_SCALE: COPY_VECTOR(pgl->materialScale[1], value); break;
    case PGL_MODEL_BIAS: COPY_VECTOR(pgl->materialBias, value); break;
    }
}

extern "C" void setModelFactor(int factor, float value) {
    PglState *pgl = pglContext();
    switch ((unsigned int)factor) {
    case PGL_MODEL_FADE:
        pgl->materialScale[0][2] = pgl->materialScale[0][1] = pgl->materialScale[0][0] = value;
        pgl->materialScale[0][3] = 1.0f;
        break;
    case PGL_MODEL_SCALE:
        pgl->materialScale[1][2] = pgl->materialScale[1][1] = pgl->materialScale[1][0] = value;
        pgl->materialScale[1][3] = 1.0f;
        break;
    case PGL_MODEL_BIAS:
        pgl->materialBias[2] = pgl->materialBias[1] = pgl->materialBias[0] = value;
        pgl->materialBias[3] = 0.0f;
        break;
    }
}

/* The four reflection axes and the two material rows go into VU1 together. */
#define VIF_UNPACK_AXES 0x6c06c0c9

float reflectionAxes[4][4] __attribute__((aligned(16), section(".bss"))) = { { 0.0f } };

extern "C" void pglUploadReflection(PglState *state) {
    unsigned int *packet = state->packet;
    u_long128 *axes = (u_long128 *)packet;
    packet[0] = DMA_CNT | 6;
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = VIF_UNPACK_AXES;
    axes[1] = *(u_long128 *)reflectionAxes[0];
    axes[2] = *(u_long128 *)reflectionAxes[1];
    axes[3] = *(u_long128 *)reflectionAxes[2];
    axes[4] = *(u_long128 *)reflectionAxes[3];
    axes[5] = *(u_long128 *)state->materialScale[1];
    axes[6] = *(u_long128 *)state->materialBias;
    state->packet = packet + 28;
    state->lightProgram = 663;
}

extern "C" void pglUpdateReflection(PglState *state) {
    VU_WAIT();
    VU_FETCH_MATRIX(state, 0, VU_MODELVIEW);
    VU_LOAD(4, environmentAxes[0]); VU_LOAD(5, environmentAxes[1]); VU_LOAD(6, environmentAxes[2]);
    VU_ROTATE(1, 4, 5, 6, 20); VU_ROTATE(2, 4, 5, 6, 21); VU_ROTATE(3, 4, 5, 6, 22);
    float (*axes)[4] = reflectionAxes;
    VU_STORE(1, axes[0]); VU_STORE(2, axes[1]); VU_STORE(3, axes[2]);
    VU_INVERT_RIGID();
    VU_TRANSFORM(1, 20, 21, 22, 23, 0, 0);
    VU_STORE(1, reflectionAxes[3]);
    axes[0][3] = -0.125f;
    axes[1][3] = reflectionShift + 0.875f;
    axes[2][3] = reflectionScaleS * (-1.0f / 6.0f);
    axes[3][3] = reflectionScaleT + 0.5f;
}


float environmentAxes[3][4] __attribute__((section(".bss"), aligned(16))) = { { 0.0f } };
