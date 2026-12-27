#include "ps2_hw.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/pgl_vu.h"
#include "core/system/pdistd_print_format.h"

/* Each mode keeps its stack pointer in a VU0 integer register. */
#define PUSH_CURRENT(pointer) VU0_PUSH_CURRENT_VI(pointer)
#define POP_CURRENT(pointer) VU0_POP_CURRENT_VI(pointer)

extern "C" {
/* Parks the current matrix in its mode's slot and loads that of the new mode. */
void pglMatrixMode(int mode) {
    PglState *pgl = pglContext();
    if (pgl->matrixMode == mode)
        return;
    VU_WAIT();
    switch (pgl->matrixMode) {
    case PGL_MODELVIEW: VU_STORE_SLOT(VU_MODELVIEW, 28, 29, 30, 31); break;
    case PGL_PROJECTION: VU_STORE_SLOT(VU_PROJECTION, 28, 29, 30, 31); break;
    case PGL_TEXCOORD: VU_STORE_SLOT(VU_TEXTURE, 28, 29, 30, 31); break;
    }
    pgl->matrixMode = mode;
    switch ((unsigned int)mode) {
    case PGL_MODELVIEW: VU_LOAD_SLOT(VU_MODELVIEW, 28, 29, 30, 31); break;
    case PGL_PROJECTION: VU_LOAD_SLOT(VU_PROJECTION, 28, 29, 30, 31); break;
    case PGL_TEXCOORD: VU_LOAD_SLOT(VU_TEXTURE, 28, 29, 30, 31); break;
    }
}

void pglPushMatrix() {
    PglState *pgl = pglContext();
    switch (pgl->matrixMode) {
    case PGL_MODELVIEW:
        if (0) pdistd::printf("%s: Stack overflow. (MODELVIEW)\n", __FUNCTION__);
        PUSH_CURRENT(11);
        break;
    case PGL_PROJECTION:
        if (0) pdistd::printf("%s: Stack overflow. (PROJECTION)\n", __FUNCTION__);
        PUSH_CURRENT(12);
        break;
    case PGL_TEXCOORD:
        if (0) pdistd::printf("%s: Stack overflow. (TEXTURE)\n", __FUNCTION__);
        PUSH_CURRENT(13);
        break;
    }
}

void pglPopMatrix() {
    PglState *pgl = pglContext();
    pgl->matrixDirty = 1;
    switch (pgl->matrixMode) {
    case PGL_MODELVIEW:
        if (0) pdistd::printf("%s: Modelview stack underflow.\n", __FUNCTION__);
        POP_CURRENT(11);
        break;
    case PGL_PROJECTION:
        if (0) pdistd::printf("%s: Projection stack underflow.\n", __FUNCTION__);
        POP_CURRENT(12);
        break;
    case PGL_TEXCOORD:
        if (0) pdistd::printf("%s: Texture stack underflow.\n", __FUNCTION__);
        POP_CURRENT(13);
        break;
    }
}
}
