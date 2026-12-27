#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/hud/hud_texture.h"

/* The unit x axis, and the point on the rim that a rotation turns it into. */
static const float ringAxis[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
float ringPoint[4] __attribute__((section(".bss"), aligned(16)));

/* Draws a strip of quads between two radii, one minus the thickness apart. A full
   circle repeats its first pair of vertices to close without a seam. */
extern "C" void drawRing(unsigned int outer, unsigned int inner, int segments,
              float start, float end, float thickness) {
    __pglFlushVertices();
    float *vertices = allocateHudVertices(segments * 6 / 4);
    unsigned int *colors = (unsigned int *)allocateHudVertices(segments * 2 / 4);
    int i;
    for (i = 0; i < segments; ++i) {
        colors[i * 2] = inner;
        colors[i * 2 + 1] = outer;
    }
    float span = start == end ? 360.0f : end - start;
    float step = span / (segments - 1);
    for (i = 0; i < segments; ++i) {
        float *vertex = vertices + i * 6;
        if (i == segments - 1 && span == 360.0f) {
            vertex[0] = vertices[0];
            vertex[1] = vertices[1];
            vertex[2] = vertices[2];
            vertex[3] = vertices[3];
            vertex[4] = vertices[4];
            vertex[5] = vertices[5];
        } else {
            pglPushMatrix();
            pglLoadIdentity();
            pglRotateZ(-start);
            projectParticle(ringPoint, ringAxis);
            vertex[0] = ringPoint[0];
            vertex[1] = ringPoint[1];
            vertex[2] = ringPoint[2];
            float scale = 1.0f - thickness;
            scaleModel(scale, scale, scale);
            projectParticle(ringPoint, ringAxis);
            vertex[3] = ringPoint[0];
            vertex[4] = ringPoint[1];
            vertex[5] = ringPoint[2];
            pglPopMatrix();
        }
        start += step;
    }
    submitHudStrip(vertices, 0, colors, 0, segments * 2);
}

/* Equal end angles draw the full circle. */
extern "C" void drawCircle(unsigned int outer, unsigned int inner, float thickness) {
    drawRing(outer, inner, 32, 0.0f, 0.0f, thickness);
}
