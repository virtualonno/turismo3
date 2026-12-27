#ifndef CORE_HUD_PARTICLE_H
#define CORE_HUD_PARTICLE_H

struct Particle;

// What drawing needs of a spark: its path, its plane and where it was last seen.
struct ParticleTrail {
    Particle *next;
    unsigned short flags;
    short speed;
    float position[4];
    float velocity[3];
    float inverseMass;
    float radius;
    float plane[4];
    float remaining;
    float lifetime;
    int type;
    float previous[3];
};

struct Particle : ParticleTrail {
    int update(float delta, void *context);
    void deactivate();
};

class ParticleManager {
    Particle *pool;
    Particle *active;
    Particle *freeList;

public:
    void recycle(Particle *particle, Particle *previous);
    void deactivateAll();
    void reset();
    void update(void *context, float delta);
};

/* Packs a color whose channels run from 0 to 1. */
unsigned int packParticleColor(float r, float g, float b, float a);

#endif
