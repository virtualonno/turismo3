#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/scene_light.h"
#include "core/graphics/surface.h"
#include "core/hud/hud_texture.h"

struct VignetteSettings {
    unsigned char reserved[2384];
    float radius[2];
    float color[2][4];
};

void drawVignette(Surface *surface, VignetteSettings *target) {
    surface->bindDraw();
    pglMatrixMode(1);
    pglLoadIdentity();
    pglOrtho(-320.0f, 320.0f, -224.0f, 224.0f, -1.0f, 1.0f);
    pglMatrixMode(0);
    pglLoadIdentity();
    float inner = target->radius[0];
    float outer = target->radius[1];
    unsigned int center = pglPackColor(target->color[0][0], target->color[0][1],
                                       target->color[0][2], target->color[0][3], 255.0f);
    unsigned int edge = pglPackColor(target->color[1][0], target->color[1][1],
                                     target->color[1][2], target->color[1][3], 255.0f);
    unsigned int *colors = (unsigned int *)allocateHudVertices(16);
    float *vertices = allocateHudVertices(48);
    float *v = vertices;
    unsigned int *rgba = colors;
    for (int i = 0; i < 32; ++i) {
        float angle = i == 31 ? 0.0f : i * 6.2831855f;
        angle /= 31.0f;
        float c = raceCosine(angle), s = raceSine(angle);
        *v++ = s * inner;
        *v++ = c * inner;
        *v++ = 0.0f;
        *v++ = s * outer;
        *v++ = c * outer;
        *v++ = 0.0f;
        *rgba++ = center;
        *rgba++ = edge;
    }
    pglDisable(15);
    pglDisable(4);
    pglDisable(5);
    pglEnable(6);
    pglDisable(8);
    pglAlphaFunc(68, 1.0f);
    submitHudStrip(vertices, 0, colors, 0, 64);
    pglEnable(15);
}
