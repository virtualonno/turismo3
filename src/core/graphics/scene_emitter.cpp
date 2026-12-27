#include "ps2_hw.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/pgl_project.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_vu.h"
#include "core/graphics/scene_emitter.h"

void resetParticle(EmitterParticle *particle, float radius, float height, float driftX, float fall, float driftZ);

void initializeSceneEmitter(SceneEmitter *emitter, EmitterParticle *particles, int count) {
    emitter->center[0] = 0.0f;
    emitter->center[1] = 0.0f;
    emitter->center[2] = 0.0f;
    emitter->center[3] = 0.0f;
    emitter->size = 8.0f;
    emitter->radius = 32.0f;
    emitter->height = 8.0f;
    emitter->range = 16.0f;
    emitter->driftX = 0.5f;
    emitter->fall = 0.01f;
    emitter->driftZ = 0.5f;
    emitter->particles = particles;
    emitter->count = count;
    for (int i = count - 1; i >= 0; --i)
        resetParticle(&emitter->particles[i], emitter->radius, emitter->height, emitter->driftX, emitter->fall, emitter->driftZ);
}

void configureSceneEmitter(SceneEmitter *emitter, float size, float radius, float height, float range, float drift, float fall) {
    emitter->center[0] = 0.0f;
    emitter->center[1] = 0.0f;
    emitter->center[2] = 0.0f;
    emitter->center[3] = 0.0f;
    emitter->size = size;
    emitter->radius = radius;
    emitter->height = height;
    emitter->range = range;
    emitter->driftX = drift;
    emitter->fall = fall;
    emitter->driftZ = drift;
    for (int i = emitter->count - 1; i >= 0; --i)
        resetParticle(&emitter->particles[i], emitter->radius, emitter->height, emitter->driftX, emitter->fall, emitter->driftZ);
}

void advanceSceneEmitter(SceneEmitter *emitter) {
    for (int i = emitter->count - 1; i >= 0; --i) {
        emitter->particles[i].x += emitter->particles[i].velocityX;
        emitter->particles[i].y += emitter->particles[i].velocityY;
        emitter->particles[i].z += emitter->particles[i].velocityZ;
    }
}

#define LOAD_PROJECTION_MATRIX() do { \
        PglState *context = pglContext(); \
        if (context->matrixMode == PGL_PROJECTION) \
            VU_COPY_CURRENT(24, 25, 26, 27); \
        else \
            VU_LOAD_SLOT(VU_PROJECTION, 24, 25, 26, 27); \
    } while (0)

/* Draws the particles over the finished frame, which they sample as a texture. */
void drawSceneEmitter(SceneEmitter *emitter) {
    PglState *state = pglContext();
    float eye[4];
    eye[0] = 0.0f;
    eye[1] = 0.0f;
    eye[2] = -emitter->range;
    eye[3] = 1.0f;
    pglPushMatrix();
    pglInvertRigidMatrix();
    projectParticle(emitter->center, eye);
    pglPopMatrix();
    pglDepthMask(0);
    pglResetDraw();
    pglTexImage(0, state->drawBuffer.image.fields.base << 6, state->drawBuffer.image.fields.format, state->drawBuffer.width);
    pglTexSize(state->drawBuffer.width, state->drawBuffer.height);
    pglTexParameter(PGL_MAX_LEVEL, 0);
    pglTexParameter(PGL_WRAP_U, PGL_REGION_CLAMP);
    pglTexParameter(PGL_WRAP_V, PGL_REGION_CLAMP);
    pglTexRegion(PGL_AXIS_U, 0, state->drawBuffer.width);
    pglTexRegion(PGL_AXIS_V, 0, state->drawBuffer.height);
    __pglFlushVertices();
    float size = emitter->size;
    LOAD_PROJECTION_MATRIX();
    int bits;
    VU0_QMFC2_NI(bits, 24);
    float zoom;
    EE_MTC1_REG(zoom, bits);
    float width = 1.0f / zoom * (emitter->radius * 2.0f);
    EE_SQRT_S_INPLACE(zoom);
    size *= zoom;
    pglAlphaFunc(PGL_BLEND_FIXED, 0.5f);
    __pglFlushVertices();
    unsigned int *packet = (unsigned int *)pglAppendGIFPacket(2);
    packet[0] = 0x8001;
    packet[1] = 0x10000000;
    packet[2] = 14;
    packet[3] = 0;
    packet += 4;
    packet[0] = 0x80808080;
    packet[1] = 1;
    packet[2] = 1;
    packet[3] = 0;
    pgluLoadClipMatrix();
    VU_WAIT();
    for (int i = emitter->count - 1; i >= 0; --i)
        drawWrappedParticle(&emitter->particles[i], emitter->center, width, emitter->height, size);
    pglDepthMask(1);
    pglResetDraw();
}
