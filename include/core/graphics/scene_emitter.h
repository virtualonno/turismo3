#ifndef CORE_GRAPHICS_SCENE_EMITTER_H
#define CORE_GRAPHICS_SCENE_EMITTER_H

struct EmitterParticle {
    float x, y, z, w;
    float velocityX, velocityY, velocityZ, velocityW;
};

/* Ambient particles that wrap around the camera. */
struct SceneEmitter {
    float center[4];
    float size, radius, height, range;
    float driftX, fall, driftZ;
    EmitterParticle *particles;
    int count;
};

void configureSceneEmitter(SceneEmitter *emitter, float size, float radius, float height, float range, float drift, float fall);
extern "C" int drawEmitterSprite(float x, float y, float z, float size);
/* Draws a particle at its place in the box of the given width and height that
   repeats around the center. A box taller than it is wide repeats by its width. */
void drawWrappedParticle(const EmitterParticle *particle, const float *center, float width,
                         float height, float size);

#endif
