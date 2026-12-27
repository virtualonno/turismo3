#include "core/graphics/pgl_state.h"
#include "core/system/pdistd_print_format.h"

#define ALLOCATE_VERTICES(state, bytes) ((state)->limit -= (bytes))
#define NOT_IMPLEMENTED() do { \
        pdistd::printf("%s: Sorry, Not yet implemented.\n", __FUNCTION__); \
    } while (0)

/* Lights a strip on the EE. A strip without normals takes the current one,
   spread over the space the colors will then overwrite. */
extern "C" void *__pglShading(PglState *state, const float *vertices, const float *normals,
                   const void *colors, int count) {
    pdistd::printf("__pglShading (): sorry.\n");
    void *out = (void *)ALLOCATE_VERTICES(state, ((count + 3) >> 2) << 4);
    if (!normals) {
        float x = state->normal[0], y = state->normal[1], z = state->normal[2];
        float *normal = (float *)out;
        normals = normal;
        for (int i = 0; i < count; ++i) {
            *normal = x;
            *++normal = y;
            *++normal = z;
            ++normal;
        }
    }
    switch (state->lightCount) {
    case 0:
    case 2:
    case 3:
    case 4:
        pglLightVertices(state, (unsigned int *)out, vertices, normals, (const unsigned int *)colors, count);
        break;
    case 1:
        NOT_IMPLEMENTED();
        break;
    }
    return out;
}
