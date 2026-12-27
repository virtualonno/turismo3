#include "ps2_hw.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_matrix.h"

/* DMA CNT, VIF FLUSH and DIRECT for a payload of qwc quadwords. */
#define CLOSE_PACKET(state, start, qwc) do { \
        unsigned int length = (qwc); \
        if (length) { \
            unsigned int *tag = (unsigned int *)(start); \
            tag[0] = DMA_CNT | length; \
            tag[1] = 0; \
            tag[2] = VIF_FLUSH; \
            tag[3] = VIF_DIRECT | length; \
            (state)->packet = tag + (length * 4 + 4); \
        } \
    } while (0)

/* Loads four floats that need not share a quadword boundary. */
struct LightVectorPair {
    unsigned long value __attribute__((packed));
};
static inline u_long128 loadVector(const float *value) {
    unsigned long high = ((const LightVectorPair *)(value + 2))->value;
    unsigned long low = ((const LightVectorPair *)value)->value;
    u_long128 result;
    EE_PCPYLD_LH(result, low, high);
    return result;
}

extern "C" void setCameraFrustum(float left, float right, float bottom, float top, float nearPlane,
                      float farPlane, float scale) {
    float inverseWidth = 1.0f / (right - left);
    float inverseHeight = 1.0f / (top - bottom);
    float inverseDepth = 1.0f / (farPlane - nearPlane);
    float matrix[16];
    matrix[0] = 2.0f * scale * inverseWidth;
    matrix[1] = 0.0f;
    matrix[2] = 0.0f;
    matrix[3] = 0.0f;
    matrix[4] = 0.0f;
    matrix[5] = 2.0f * scale * inverseHeight;
    matrix[6] = 0.0f;
    matrix[7] = 0.0f;
    matrix[8] = (right + left) * inverseWidth;
    matrix[9] = (top + bottom) * inverseHeight;
    matrix[10] = -(farPlane + nearPlane) * inverseDepth;
    matrix[11] = -1.0f;
    matrix[12] = 0.0f;
    matrix[13] = 0.0f;
    matrix[14] = -2.0f * farPlane * nearPlane * inverseDepth;
    matrix[15] = 0.0f;
    pglMultiplyMatrix(matrix);
}

extern "C" void pglOrtho(float left, float right, float bottom, float top, float nearPlane, float farPlane) {
    float matrix[16];
    matrix[0] = 2.0f / (right - left);
    matrix[1] = 0.0f;
    matrix[2] = 0.0f;
    matrix[3] = 0.0f;
    matrix[4] = 0.0f;
    matrix[5] = 2.0f / (top - bottom);
    matrix[6] = 0.0f;
    matrix[7] = 0.0f;
    matrix[8] = 0.0f;
    matrix[9] = 0.0f;
    matrix[10] = -2.0f / (farPlane - nearPlane);
    matrix[11] = 0.0f;
    matrix[12] = (left + right) / (left - right);
    matrix[13] = (bottom + top) / (bottom - top);
    matrix[14] = (nearPlane + farPlane) / (nearPlane - farPlane);
    matrix[15] = 1.0f;
    pglMultiplyMatrix(matrix);
}

/* Takes count quadwords of vertex data from the end of the packet buffer. */
extern "C" float *allocateHudVertices(int count) {
    PglState *pgl = pglContext();
    return (float *)(pgl->limit -= count * 16);
}

extern "C" PglRegisterWrite *pglAppendGIFPacket(int qwc) {
    PglState *pgl = pglContext();
    PglRegisterWrite *packet = (PglRegisterWrite *)pgl->packet;
    CLOSE_PACKET(pgl, packet, qwc);
    return packet + 1;
}

extern "C" int pglPrimitiveFlags(int flags) {
    PglState *pgl = pglContext();
    return pgl->primitive | flags;
}

extern "C" void pglLightParameter(int light, int property, const float *value) {
    PglState *pgl = pglContext();
    if ((unsigned int)(light - PGL_LIGHT0) >= 8)
        return;
    switch ((unsigned int)property) {
    case PGL_AMBIENT:
    case PGL_DIFFUSE:
    case PGL_SPECULAR:
    case PGL_SPOT_DIRECTION:
    case PGL_POSITION: {
        u_long128 vector = loadVector(value);
        pglSetLightVector(pgl, &pgl->lights[light - PGL_LIGHT0], property, vector);
        break;
    }
    case PGL_SPOT_EXPONENT:
    case PGL_SPOT_CUTOFF:
    case PGL_CONSTANT_ATTENUATION:
    case PGL_LINEAR_ATTENUATION:
    case PGL_QUADRATIC_ATTENUATION:
        pglSetLightScalar(pgl, &pgl->lights[light - PGL_LIGHT0], property, *value);
        break;
    }
}

extern "C" void pglSetAmbient(int parameter, const float *value) {
    PglState *pgl = pglContext();
    switch ((unsigned int)parameter) {
    case PGL_GLOBAL_AMBIENT:
        pgl->globalAmbient[0] = value[0];
        pgl->globalAmbient[1] = value[1];
        pgl->globalAmbient[2] = value[2];
        pgl->globalAmbient[3] = value[3];
        break;
    case PGL_LOCAL_VIEWER:
        if (value[0] != 0.0f)
            pgl->lightDirty |= LIGHT_LOCAL_VIEWER;
        else
            pgl->lightDirty &= ~LIGHT_LOCAL_VIEWER;
        break;
    case 2:
        break;
    case PGL_VIEWER_POSITION:
        pgl->lightModel[0] = value[0];
        pgl->lightModel[1] = value[1];
        pgl->lightModel[2] = value[2];
        pgl->lightModel[3] = value[3];
        break;
    }
}
