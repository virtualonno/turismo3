#ifndef LOADER_TEXTURE_SET_H
#define LOADER_TEXTURE_SET_H

#include "eestruct.h"

void blendPalette(unsigned int stateAddress);

namespace pdistd {

struct GsMiptbp {
    u_long TBP0 : 14;
    u_long TBW0 : 6;
    u_long TBP1 : 14;
    u_long TBW1 : 6;
    u_long TBP2 : 14;
    u_long TBW2 : 6;
    u_long pad60 : 4;
};

struct TextureEntry {
    sceGsTex0 tex0;
    sceGsTex1 tex1;
    GsMiptbp miptbp1;
    GsMiptbp miptbp2;
    unsigned long long clamp;
    void bind();
};

struct TextureTransfer {
    void *pixels;
    unsigned short dbp;
    unsigned char dbw;
    unsigned char psm;
    unsigned short width;
    unsigned short height;
};

struct PaletteAnimKey {
    float duration;
    unsigned int *colors;
};

struct PaletteAnim {
    unsigned short id;
    unsigned short loopMode;
    unsigned short colorCount;
    unsigned short keyCount;
    unsigned int *destPalette;
    PaletteAnimKey *keys;
    unsigned short curKey;
    unsigned short nextKey;
    float elapsed;
    float blendWeight;
    short playState;
    signed char direction;
    unsigned char dirty;

    void reset();
    void blend();
    void step(float delta);
};

struct PaletteAnimSet {
    unsigned short count;
    unsigned short reserved;
    PaletteAnim *anims;

    void relocate(int delta);
    void update();
    void step(int targetId, float delta);
    void reset();
};

struct TextureSet {
    unsigned int header;
    TextureSet *self;
    void *reserved;
    unsigned int flags;
    unsigned short baseBlock;
    unsigned short blockCount;
    unsigned short texCount;
    unsigned short transferCount;
    TextureEntry *textures;
    TextureTransfer *transfers;
    void **extraTable;
    PaletteAnimSet *animSet;

    TextureSet *relocateVram(unsigned int vramAddress);
    TextureSet *relocatePointers();
    void updatePaletteAnims();
    void stepPaletteAnims(int targetId, float delta);
    void decrementPaletteAnimLoop(int targetId);
    void resetPaletteAnims();
    void uploadTransfers();
};

}

// Move a stored pointer by the distance its container has moved.
#define REBASE(ptr) do { (ptr) = (typeof(ptr))((char *)(ptr) + delta); } while (0)
#define RELOCATE_PTR(ptr) do { if (ptr) REBASE(ptr); } while (0)

#endif
