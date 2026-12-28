#ifndef CORE_RACE_SPRITE_SORTER_H
#define CORE_RACE_SPRITE_SORTER_H

#include "core/race/particle_pool.h"

struct TexTable;

struct ParticleSprite {
    short next;
    unsigned char spritePad;
    unsigned char kind;
    unsigned color;
    float size;
    float fade, strength;
    float rotation;
    unsigned char rotationTail[32 - 24];
    float position[3];
    float groundHeight;
    float ground[4];
};

struct ParticleScene {
    unsigned char sceneHeader[16];
    unsigned flags;
    unsigned char sceneBody[0x4d0 - 20];
    ParticleKind kinds[16];
    float tint;
    int widthDivisor;
    int alphaTest;
    int heightDivisor;
};

struct SpriteDepth {
    float x, y, depth;
    int sprite;
};

// The particle pool as its drawing half sees it.
struct SpriteSorter {
    ParticleSprite *sprites;
    short first;
    unsigned char bucketStorage[52 - 6];
    TexTable *textures;
    ParticleScene *scene;
    const float (*uvs)[2];
    const float (*vertices)[3];
    const float *plane;
    float *view;
    unsigned *packetStart;
    unsigned *packet;
    float nearOpacity, opacityRange, fadeDistance;

    unsigned spriteColor(const SpriteDepth *entry);
    void sortByDepth(SpriteDepth *entries, int first, int last);
};

#endif
