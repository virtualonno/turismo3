#include "ps2_hw.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_project.h"
#include "core/graphics/pgl_vu.h"

/* Loads a vector from four floats, a doubleword for each pair. */
#define WORD_BITS(value) (*(unsigned int *)&(value))
#define VU_LOAD_FLOATS(v, x, y, z, w) do { \
        u_long128 vector; \
        PCPYLD(vector, (unsigned long)WORD_BITS(w) << 32 | WORD_BITS(z), \
               (unsigned long)WORD_BITS(y) << 32 | WORD_BITS(x)); \
        VU0_QMTC2_NI(vector, v); \
    } while (0)

/* Projects a model point with and without an offset in view depth, and takes the
   difference as the depth offset. It subtracts w, which the division has made one
   in both, rather than z. */
extern "C" void setModelPointDepthOffset(float offset, float x, float y, float z) {
    PglState *pgl = pglContext();
    VU_FETCH_MATRIX(pgl, 0, VU_MODELVIEW);
    VU_WAIT();
    VU_LOAD_FLOATS(1, x, y, z, offset);
    VU_TRANSFORM(2, 20, 21, 22, 23, 1, 0);
    VU0_VMOVE_XYW(3, 2);
    VU0_VADDW_Z(3, 2, 1);
    VU_FETCH_MATRIX(pgl, 1, VU_PROJECTION);
    VU_WAIT();
    VU_TRANSFORM(2, 20, 21, 22, 23, 2, 2);
    VU_TRANSFORM(3, 20, 21, 22, 23, 3, 3);
    VU_DIVIDE(2);
    VU_DIVIDE(3);
    VuVector projected, shifted;
    VU_STORE(2, &projected);
    VU_STORE(3, &shifted);
    pgl->depthOffset = shifted.w - projected.w;
    pglUpdateDepthRange(pgl);
}
