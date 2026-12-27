#include "core/graphics/pgl_reflection.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/scene_light.h"

extern "C" void pglSetupDisplayListLighting(PglState *state, PglDisplayList *list) {
    unsigned int mode = list->type;
    int type = mode & 0x1f;
    int offsetMode = mode >> 5;

    state->lightProgram = 78;
    state->lightProgramMode = 0;
    state->colorScale = (list->flags & 1) ? 255.0f : 128.0f;
    state->alphaScale = (list->flags & 2) ? 255.0f : 128.0f;
    switch (type) {
    case 0:
    case 1:
        break;
    case 2:
        pglUpdateTextureProjection(state);
        break;
    case 3:
        pglUpdateReflection(state);
        break;
    case 4:
    case 5:
        break;
    }
    state->lightProgramOffset = 0;
    switch (offsetMode) {
    case 0:
        break;
    case 1:
        state->lightProgramOffset = -2;
        break;
    case 2:
        state->lightProgramOffset = -4;
        break;
    case 3:
        state->lightProgramOffset = -6;
        break;
    }
}
