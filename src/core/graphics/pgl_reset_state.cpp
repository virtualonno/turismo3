#include "core/graphics/pgl_state.h"

extern "C" {
void pglResetState() {
    pglInitState(pglContext());
}
void pglResetTransform() {
    pglInitTransform(pglContext());
}
void pglResetLighting() {
    pglInitLights(pglContext());
    pglInitMaterials(pglContext());
}
void pglResetDraw() {
    pglInitDraw(pglContext());
}
int pglInFrame() {
    PglState *pgl = pglContext();
    return pgl->inFrame;
}
}
