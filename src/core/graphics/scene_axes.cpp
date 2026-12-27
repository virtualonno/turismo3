#include "ps2_hw.h"
#include "core/graphics/pgl_reflection.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_vu.h"

void setSceneAxes(float upX, float upY, float upZ, float x, float y, float z) {
    PglState *state = pglContext();
    VU_WAIT();
    volatile float direction[4], up[4];
    direction[0] = x;
    direction[1] = y;
    direction[2] = z;
    up[0] = upX;
    up[1] = upY;
    up[2] = upZ;
    VU_LOAD(2, direction);
    VU_LOAD(3, up);
    VU0_VOPMULA_XYZ(2, 3);
    VU0_VOPMSUB_XYZ(4, 3, 2);
    VU_NORMALIZE(3);
    VU_NORMALIZE(4);
    VU0_VOPMULA_XYZ(3, 4);
    VU0_VOPMSUB_XYZ(2, 4, 3);
    VU_STORE(4, sceneAxes[2]);
    VU_STORE(3, sceneAxes[1]);
    VU_STORE(2, sceneAxes[0]);

    // Transform the eye and the negative view Z axis back into scene space.
    VU_FETCH_MATRIX(state, 0, VU_MODELVIEW);
    VU_INVERT_RIGID();
    VU_STORE(20, viewRotation[0]);
    VU_STORE(21, viewRotation[1]);
    VU_STORE(22, viewRotation[2]);
    VU0_VSUB_XY(1, 0, 0);
    VU0_VSUBW_Z(1, 0, 0);
    VU_TRANSFORM(2, 20, 21, 22, 23, 0, 0);
    VU_ROTATE(1, 20, 21, 22, 1);
    VU_STORE(2, reflectionOrigin);
    VU_STORE(1, direction);
    float dirX = direction[0];
    float dirY = direction[1];
    float dirZ = direction[2];
    setReflectionDirection(dirX, dirY, dirZ);
}

float sceneAxes[3][4] __attribute__((aligned(16), section(".bss"))) = { { 0.0f } };
float viewRotation[3][4] __attribute__((aligned(16), section(".bss"))) = { { 0.0f } };
float reflectionOrigin[12] __attribute__((aligned(16), section(".bss"))) = { 0.0f };
