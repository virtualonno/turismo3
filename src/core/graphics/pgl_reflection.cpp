#include "ps2_hw.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_reflection.h"
#include "core/graphics/pgl_vu.h"

extern "C" void pglSinCosVector(float degrees);
float atan2Eighths(float param_0, float param_1);

/* Measures the heading of a world direction, turns the environment texture by it,
   and turns the scene axes to face it. */
extern "C" void setReflectionDirection(float x, float y, float z) {
    VU_WAIT();
    volatile float direction[4];
    direction[0] = x;
    direction[1] = y;
    direction[2] = z;
    /* All three products use the first axis. */
    VU_LOAD(9, direction);
    VU_LOAD(1, sceneAxes[0]);
    VU_LOAD(2, sceneAxes[1]);
    VU_LOAD(3, sceneAxes[2]);
    VU0_VMULAX_XYZW(1, 9);
    VU0_VMADDAY_XYZW(1, 9);
    VU0_VMADDZ_XYZW(9, 1, 9);
    VU_STORE(9, direction);
    reflectionShift = -((atan2Eighths(direction[2], direction[0]) + 1.0f) * 0.125f);
    pglSinCosVector(reflectionShift * -360.0f);
    VU0_BUILD_YAW_ROTATION_456();
    VU_LOAD(1, sceneAxes[0]);
    VU_LOAD(2, sceneAxes[1]);
    VU_LOAD(3, sceneAxes[2]);
    VU_ROTATE(1, 4, 5, 6, 1);
    VU_ROTATE(2, 4, 5, 6, 2);
    VU_ROTATE(3, 4, 5, 6, 3);
    VU_LOAD(4, viewRotation[0]);
    VU_LOAD(5, viewRotation[1]);
    VU_LOAD(6, viewRotation[2]);
    VU_ROTATE(4, 1, 2, 3, 4);
    VU_ROTATE(5, 1, 2, 3, 5);
    VU_ROTATE(6, 1, 2, 3, 6);
    VU_STORE(4, environmentAxes[0]);
    VU_STORE(5, environmentAxes[1]);
    VU_STORE(6, environmentAxes[2]);
}

/* Aims the reflection axes at a world position. */
extern "C" void setReflectionTarget(PglState *state, float x, float y, float z) {
    setReflectionDirection(x - reflectionOrigin[0], y - reflectionOrigin[1],
                           z - reflectionOrigin[2]);
}
