#include "ps2_hw.h"
#include "core/graphics/pgl_project.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_vu.h"

#define FLOAT_BITS(bits, value) EE_MFC1_REG(bits, value)
#define SELECT_DEPTH_FOG(fog, depth, eye, result) do { \
        if ((depth) <= (eye)) \
            (fog) = 255; \
        else \
            (fog) = (result) >> 32; \
    } while (0)

extern "C" void pglSetVertexDepth(float depth) {
    PglState *pgl = pglContext();
    VU_WAIT();
    VU_FETCH_MATRIX(pgl, 1, VU_PROJECTION);
    VU0_VMOVE_XYZW(2, 0);
    VU0_VSUBW_XYZW(3, 0, 0);
    int z;
    FLOAT_BITS(z, depth);
    VU0_QMTC2_NI(z, 1);
    VU0_VSUBX_Z(2, 2, 1);
    VU_TRANSFORM(1, 20, 21, 22, 23, 2, 2);
    VU_LOAD(23, pgl->viewportScale);
    VU_LOAD(22, pgl->viewportOffset);
    VU_LOAD(21, pgl->viewportMin);
    VU_LOAD(20, pgl->viewportMax);
    VU0_PROJECT_VERTEX_DEPTH();
    long result;
    VU0_QMFC2_NI(result, 1);
    EE_PCPYUD_ZERO(result, result);
    float eye = 0.0f;
    z = result;
    int fog;
    SELECT_DEPTH_FOG(fog, depth, eye, result);
    pgl->depthFog = fog << 24 | z;
}
