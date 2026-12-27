#include "ps2_hw.h"
#include "core/graphics/pgl_state.h"

#define CLAMP(result, value, low, high) do { \
        float bounded = (low); \
        bounded = (value) >? bounded; \
        (result) = bounded <? (high); \
    } while (0)

extern "C" {
/* Applies a color to one or both faces. The shininess property takes the
   packed color as a plain number. */
void pglApplyColorMaterial(int face, int property, unsigned int color) {
    PglState *pgl = pglContext();
    if (property == PGL_SHININESS) {
        float value = color;
        float limit = 128.0f;
        float shininess;
        CLAMP(shininess, value, 0.0f, limit);
        int packed = pglPackExponent(shininess);
        if (face & PGL_FRONT) {
            pgl->materials[0].shininess = shininess;
            pgl->materials[0].shininessTable = 0;
            pgl->materials[0].packedShininess = packed;
        }
        if (face & PGL_BACK) {
            pgl->materials[1].shininess = shininess;
            pgl->materials[1].packedShininess = packed;
            pgl->materials[1].shininessTable = 0;
        }
        pgl->lightDirty |= LIGHT_COLORS;
        return;
    }
    /* Each channel divided by 255. */
    u_long128 rgba;
    VU0_UNPACK_RGBA_NORM255(rgba, color);
    if (face & PGL_FRONT)
        pglSetMaterial(pgl, 0, property, rgba);
    if (face & PGL_BACK)
        pglSetMaterial(pgl, 0, property, rgba);
}
}
