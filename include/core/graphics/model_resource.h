#ifndef CORE_GRAPHICS_MODEL_RESOURCE_H
#define CORE_GRAPHICS_MODEL_RESOURCE_H

#include "core/graphics/display_list.h"
#include "core/graphics/model_tracks.h"

struct TexSlot;
struct ModelResource;
void *relocateTexture(void *texture);
/* Point a texture table, or every table of a model, at another set of images. */
void changeTextureVariant(TexSlot *table, int variant);
extern "C" void selectTextureVariant(ModelResource *model, int variant);
extern "C" {
void initializeModelChannels(TexSlot *texture);
void updateModelChannels(TexSlot *texture, float step, int id);
void decrementModelChannels(TexSlot *texture, int id);
}

/* A display list of a model file. */
struct ModelPacket {
    PglDisplayList list;

    ModelPacket *fixup();
};

struct ModelMaterial {
    unsigned parameters[18];
    char *data;
    unsigned flags;
};

struct ModelResource {
    unsigned magic;
    ModelResource *base;
    unsigned header[2];
    unsigned short passCount, packetCount, materialCount, textureCount;
    unsigned short textureVariantCount, variantCount;
    unsigned flags;
    char **passes;
    ModelPacket **packets;
    ModelMaterial *materials;
    TexSlot **textures;
    char *data;
    TexSlot ***textureVariants;
    ModelMaterial **variants;
    ModelTracks::TrackList *tracks;

    void fixup();
    void prepare();
    void advance(int id, float step);
    void prepareTextures();
    void decrementChannels(int id);
    void beginDraw();
    void drawParts(int mode);
    void endDraw();
    void draw(int mode);
};

struct BillboardEntry {
    unsigned short index, state;
    float x, y, z;
};

struct BillboardList {
    unsigned short count, flags;
    BillboardEntry entries[1];
};

struct BillboardShape {
    float halfWidth, height;
    char *texCoords, *colors;
};

struct ModelPassHeader {
    unsigned magic;
    ModelPassHeader *base;
    char *data;
    unsigned flags;
    unsigned short count, materialCount, shapeCount, packetCount;
    BillboardList **passes;
    TexSlot *texture;
    ModelMaterial *materials;
    BillboardShape *shapes;
    ModelPacket **packets;

    void fixup();
};

namespace ModelSet {
struct Model;
void selectVariant(Model *model, int index);
/* Takes the address of the Callback that decides how the models which follow are
   drawn, or 0. */
void setRenderMode(int callback);
struct Bounds { float x, y, z, radius; };
float projectedDepth(const void *position);
int boundsLevel(const Bounds *bounds);
}

#endif
