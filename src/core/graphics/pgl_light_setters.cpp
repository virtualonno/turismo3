#include "core/graphics/float_limits.h"
#include "ps2_hw.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_vu.h"

float pglCosDegrees(float angle);

extern "C" void pglSetLightScalar(PglState *state, PglLight *light, int property, float value) {
    switch (property) {
    case PGL_SPOT_EXPONENT: {
        float exponent = clamp(value, 0.0f, 128.0f);
        light->spotExponent = exponent;
        light->spotTable = 0;
        light->packedExponent = pglPackExponent(exponent);
        break;
    }
    case PGL_SPOT_CUTOFF:
        light->cutoff = value;
        /* 180 degrees is a light without a cone. */
        if (value != 180.0f)
            light->cosCutoff = pglCosDegrees(value);
        break;
    case PGL_CONSTANT_ATTENUATION: light->constant = value; break;
    case PGL_LINEAR_ATTENUATION: light->exponent = value; break;
    case PGL_QUADRATIC_ATTENUATION: light->scale = value; break;
    }
}

extern "C" void pglSetLightVector(PglState *state, PglLight *light, int property, u_long128 value) {
    switch ((unsigned int)property) {
    case 0: *(u_long128 *)light->ambient = value; break;
    case 1: *(u_long128 *)light->diffuse = value; break;
    case 4: *(u_long128 *)light->specular = value; break;
    case 13:
        VU_WAIT();
        VU0_QMTC2_NI(value, 2);
        if (((float *)&value)[3] == 0.0f)
            VU_NORMALIZE(2);
        VU_FETCH_MATRIX(state, 0, VU_MODELVIEW);
        VU_TRANSFORM(2, 20, 21, 22, 23, 2, 2);
        VU_STORE(2, light->position);
        break;
    case 5:
        VU_WAIT();
        VU0_QMTC2_NI(value, 2);
        VU_NORMALIZE(2);
        VU_FETCH_MATRIX(state, 0, VU_MODELVIEW);
        VU_TRANSFORM(2, 20, 21, 22, 23, 2, 2);
        VU_STORE(2, light->direction);
        break;
    }
    if (light->enabled)
        state->lightDirty |= 1;
}
