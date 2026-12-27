#include "ps2_hw.h"
#include "core/graphics/pgl_state.h"

extern "C" {

void pgluSyncMatrix() {
    PglState *state = pglContext();
    if (state->matrixDirty) pgluUpdateMatrix(state);
    vu0_vnop();
}

// VF23 down to VF20 receive the viewport scale, offset, minimum and maximum.
#define loadViewport(state) do { \
    VU0_LQC2_MEM(23, *(state)->viewportScale); \
    VU0_LQC2_MEM(22, *(state)->viewportOffset); \
    VU0_LQC2_MEM(21, *(state)->viewportMin); \
    VU0_LQC2_MEM(20, *(state)->viewportMax); \
} while (0)

void pgluLoadClipMatrix() {
    PglState *state = pglContext();
    if (state->matrixDirty) pgluUpdateMatrix(state);
    loadViewport(state);
}

void pgluLoadViewport() {
    PglState *state = pglContext();
    loadViewport(state);
}

// The current matrix stays in VF28-VF31.
#define moveCurrentMatrix() VU0_MOVE_CURRENT_TO_20_23()

// The other matrix modes are parked in VU0 memory, four vectors each.
#define loadParkedMatrix(slot) VU0_LOAD_PARKED_20_23(slot)

void pgluLoadModelMatrix() {
    PglState *state = pglContext();
    if (state->matrixMode == 0) {
        moveCurrentMatrix();
    } else {
        loadParkedMatrix(4);
    }
}

void pgluLoadProjectionMatrix() {
    PglState *state = pglContext();
    if (state->matrixMode == 1) {
        moveCurrentMatrix();
    } else {
        loadParkedMatrix(8);
    }
}

}
