#ifndef CORE_GRAPHICS_TEXTURE_CHANNELS_H
#define CORE_GRAPHICS_TEXTURE_CHANNELS_H

#include "core/graphics/pgl.h"

struct PaletteKey {
    float time;
    unsigned *colors;
};

/* A looping palette animation blends the colors of two neighbouring keys. */
struct PaletteChannel {
    unsigned short id, mode;
    unsigned short colorCount, keyCount;
    unsigned *output;
    PaletteKey *keys;
    unsigned short first, second;
    float time, weight;
    short holdCount;
    signed char active;
    unsigned char dirty;
};

struct TextureChannels {
    unsigned short count;
    unsigned short countPad;
    PaletteChannel *channels;

    void relocate(int delta);
    void initialize();
};

struct TextureImage {
    char *pixels;
    unsigned short base, format;
    unsigned short width, height;
};

/* A relocatable texture table. The variants list alternative palettes; the
   channels animate them. */
struct TexSlot {
    unsigned magic;
    TexSlot *base;
    char *data;
    unsigned headerReserved;
    unsigned short page, blocks;
    unsigned short entryCount, imageCount;
    PglTexture *entries;
    TextureImage *images;
    int *variants;
    TextureChannels *channels;
};

#endif
