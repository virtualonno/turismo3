#ifndef CORE_GRAPHICS_TEXTURE_H
#define CORE_GRAPHICS_TEXTURE_H

#include "core/graphics/pgl.h"

/* The pixels live in GS memory. The register descriptors can be borrowed
   from the input table, stored inline for a single image, or copied. */
class Texture {
public:
    int base;
    int size;
    PglTexture *entries;
    int count;
    int ownsEntries;
    PglTexture single;

    Texture();
    ~Texture();
    int allocate(int size);
    void release();
    void load(TexTable *table);
    void load(int format, int width, int height, const void *pixels);
    void copyEntries();
};

#endif
