#include "core/graphics/scene_emitter.h"

float menuRandom(float low, float high);

void resetParticle(EmitterParticle *particle, float radius, float height, float driftX, float fall, float driftZ) {
    particle->x = menuRandom(-radius, radius);
    particle->y = menuRandom(-height * 0.5f, height * 0.5f);
    particle->z = menuRandom(-radius, radius);
    particle->w = 1.0f;
    particle->velocityX = menuRandom(-driftX, driftX);
    particle->velocityY = fall;
    particle->velocityZ = menuRandom(-driftZ, driftZ);
    particle->velocityW = 0.0f;
}
