#ifndef CORE_GRAPHICS_TIRE_RESOURCES_H
#define CORE_GRAPHICS_TIRE_RESOURCES_H

#include "core/graphics/vram_texture_buffer.h"

/* How one brake disc is drawn. */
struct TireProfile {
    int flags;      // bit 0 adds the common texture over the disc
    int data[3];
};

/* A brake caliper. It covers part of the disc, to one side of the center. */
struct TireVariant {
    float halfHeight, halfWidth;    // extent of the printed face
    float centerY, centerZ;
    unsigned char data[16];
};

/* The file race/brake.bin: the brakes that show through the wheels of a race car. The
   base is the address where its stored pointers are valid. */
struct TireTextures {
    unsigned magic, base;
    unsigned char header[8];
    TexTable *textures;

    int upload();
};

struct TireResources : TireTextures {
    /* Indexes of the first disc, of the first caliper and of what is added over a disc. */
    int tireBase, variantBase, commonTexture;
    TireProfile *profiles;
    TireVariant *variants;
};

extern TireResources *tireResources;
extern int tireTextureLoaded;

extern "C" void fixupTireResources(TireResources *resources);
void releaseTireResources(void);
/* Keep the textures in video memory while the wheels are drawn. */
void uploadTireTexture(void);
void releaseTireTexture(void);

#endif
