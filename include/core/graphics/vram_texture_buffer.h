#ifndef CORE_GRAPHICS_VRAM_TEXTURE_BUFFER_H
#define CORE_GRAPHICS_VRAM_TEXTURE_BUFFER_H

#include "core/graphics/pgl.h"

/* Textures resident in GS local memory for as long as the buffer lives. The
   register descriptors can be borrowed from the input table, stored inline for
   a single image, or copied. */
struct VramTextureBuffer {
    int vramAddr;
    int vramSize;
    PglTexture *sysBuf;
    int textureCount;
    int ownsSysBuf;
    PglTexture single;

    ~VramTextureBuffer();
    int allocate(int size);
    void release();
    void upload(TexTable *table);
    void upload(int format, int width, int height, const void *pixels);
    void copyTextures();

    VramTextureBuffer();
};

#endif
