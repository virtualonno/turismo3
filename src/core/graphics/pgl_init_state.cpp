#include "ps2_hw.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/pgl_vu.h"
#include <string.h>

extern const float floatMaximumRef[] __asm__("floatMaximum");
extern char attributeStack[4096];
extern char *attributeTop;

extern "C" {
void pglInitDisplay(unsigned char reset, int interlace, int mode, int frame);

/* Gives each matrix mode an identity and an empty stack. */
void pglInitTransform(PglState *state) {
    pglLoadIdentity();
    VU0_CTC2_NI_VI(VU_MODELVIEW_STACK, 11);
    VU0_CTC2_NI_VI(VU_PROJECTION_STACK, 12);
    VU0_CTC2_NI_VI(VU_TEXTURE_STACK, 13);
    VU_STORE_SLOT(VU_MODELVIEW, 28, 29, 30, 31);
    VU_STORE_SLOT(VU_PROJECTION, 28, 29, 30, 31);
    VU_STORE_SLOT(VU_TEXTURE, 28, 29, 30, 31);
    state->matrixDirty = 1;
    state->matrixMode = 0;
    state->depthValid = 0;
    state->viewportMin[0] = floatMaximumRef[0];
    state->viewportMin[1] = floatMaximumRef[0];
    state->viewportMin[2] = floatMaximumRef[0];
    state->viewportMax[0] = 0.5f;
    state->viewportMax[2] = 1.0f;
    state->viewportMax[3] = 1.0f;
    state->viewportMin[3] = floatMaximumRef[0];
    state->viewportOffset[3] = 255.0f;
    state->viewportMax[1] = 0.5f;
    state->fogNear = 0.0f;
    state->fogFar = 1.0f;
    attributeTop = attributeStack;
}

void pglInitLights(PglState *state) {
    memset(state->lights, 0, sizeof(state->lights));
    state->lights[0].ambient[3] = 1.0f;
    state->lights[0].diffuse[0] = 1.0f;
    state->lights[0].diffuse[1] = 1.0f;
    state->lights[0].diffuse[2] = 1.0f;
    state->lights[0].diffuse[3] = 1.0f;
    state->lights[0].specular[0] = 1.0f;
    state->lights[0].specular[1] = 1.0f;
    state->lights[0].specular[2] = 1.0f;
    state->lights[0].specular[3] = 1.0f;
    state->lights[0].position[2] = 1.0f;
    state->lights[0].constant = 1.0f;
    state->lights[0].scale = 1.0f;
    state->lights[0].direction[2] = -1.0f;
    state->lights[0].cutoff = 180.0f;
    state->lights[0].exponent = 0.0f;
    float zero = state->lights[0].exponent;
    state->lights[0].packedExponent = pglPackExponent(zero);
    state->globalAmbient[3] = 1.0f;
    state->lightModel[2] = state->lightModel[1] = state->lightModel[0] = zero;
    state->lightModel[3] = 1.0f;
    state->globalAmbient[2] = state->globalAmbient[1] = state->globalAmbient[0] = 0.2f;
    state->lightDirty = LIGHT_STALE;
    state->lightCount = 2;
}

void pglInitMaterials(PglState *state) {
    memset(state->materials, 0, sizeof(state->materials));
    state->materials[0].ambient[3] = 1.0f;
    state->materials[0].diffuse[3] = 1.0f;
    state->materials[0].specular[3] = 1.0f;
    state->materials[0].emission[3] = 1.0f;
    state->materials[0].ambient[2] = state->materials[0].ambient[1] = state->materials[0].ambient[0] = 0.2f;
    state->materials[0].diffuse[2] = state->materials[0].diffuse[1] = state->materials[0].diffuse[0] = 0.8f;
    state->materials[0].packedShininess = pglPackExponent(0.0f);
    state->materialScale[1][2] = state->materialScale[1][1] = state->materialScale[1][0] =
        state->materialScale[0][3] = state->materialScale[0][2] =
        state->materialScale[0][1] = state->materialScale[0][0] = 1.0f;
    state->materialBias[3] = state->materialBias[2] = state->materialBias[1] = state->materialBias[0] = 0.0f;
    state->materialScale[1][3] = 1.0f;
    state->colorProperty = PGL_AMBIENT_AND_DIFFUSE;
    state->colorFace = PGL_FRONT;
    state->colorMaterial = 0;
}

void pglInitDraw(PglState *state) {
    ((unsigned char *)&state->texa)[0] = 0;
    ((unsigned char *)&state->texa)[4] = 128;
    state->texa &= ~0x8000L;
    state->dirty |= DIRTY_TEXA | DIRTY_CLAMP | DIRTY_TEX1 | DIRTY_TEX0 |
                    DIRTY_MIPTBP1 | DIRTY_MIPTBP2;
    state->tex0 = 1L << 34;
    state->tex1 = 0x60;
    state->tex2 = 0x2000000001300000L;
    state->miptbp2 = 0;
    state->clamp = 0;
    state->miptbp1 = 0;
}

void pglInitState(PglState *state) {
    memset(state, 0, sizeof(*state));
    state->uncached = 0;
    *(unsigned long *)&state->colclamp |= 1;
    *(unsigned long *)&state->prmodecont |= 1;
    *(unsigned long *)&state->zbuf &= ~(1L << 32);
    state->dirty = PGL_ALL_REGISTERS;
    *(unsigned short *)&state->primitive = 8;
    state->color = 0xffffffff;
    state->scaledColor = 0x80808080;
    state->nearDepth = 0.0f;
    state->farDepth = 1.0f;
    state->normal[0] = 0.0f;
    state->normal[1] = 0.0f;
    state->normal[2] = 1.0f;
    state->normal[3] = 0.0f;
    *(int *)&state->drawMode = PGL_BACK;
    *(int *)&state->readMode = PGL_NORMAL_WINDING;
    state->fogExtended = 1;
    state->fogEnabled = 0;
    state->program = 830;
    pglInitDraw(state);
    pglInitTransform(state);
    pglInitLights(state);
    pglInitMaterials(state);
}

void pglInit(int mode) { pglInitDisplay(1, 1, mode, 1); }
}
