#include "core/graphics/pgl.h"
#include "core/graphics/vram.h"
#include "core/hud/hud_texture.h"
#include "logger_session.h"

void relocateTexture(void *);
extern float raceSine(float);
extern float raceCosine(float);

struct TextureResource {
    int tag;
    unsigned base;
    int reserved[10];
    unsigned texture;
};

void relocateTextureResource(TextureResource *resource)
{
    unsigned delta = (unsigned)resource - resource->base;
    resource->base = (unsigned)resource;
    resource->texture += delta;
    relocateTexture((void *)resource->texture);
}

struct TexSlot;
extern void useStripTexture(PglTexture *texture);
extern void changeTextureVariant(TexSlot *table, int variant);

namespace gt2k_menu {

struct ReplayRangeTexture {
    unsigned char pad00[0x10];
    int width;
    int height;
    unsigned char pad18[0x30 - 0x18];
    TexTable *table;
};

struct ReplayUv {
    float u, v;
};

void drawReplayRange(int texturePtr, float x, float y, float w, float h, int variant) {
    ReplayRangeTexture *tex = reinterpret_cast<ReplayRangeTexture *>(texturePtr);
    pglDisable(5);
    pglDisable(8);
    pglDisable(4);
    pglColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    pglEnable(6);
    pglAlphaFunc(68, 1.0f);
    HudPoint *verts = reinterpret_cast<HudPoint *>(allocateHudVertices(3));
    verts[0].x = x;
    verts[0].y = y;
    verts[0].z = 0.0f;
    verts[1].x = x + w;
    verts[1].y = y;
    verts[1].z = 0.0f;
    verts[2].x = x;
    verts[2].y = y + h;
    verts[2].z = 0.0f;
    verts[3].x = x + w;
    verts[3].y = y + h;
    verts[3].z = 0.0f;
    ReplayUv *uvs = reinterpret_cast<ReplayUv *>(allocateHudVertices(2));
    int tw = tex->width;
    float uMax = static_cast<float>(tw) / static_cast<float>(hudTextureSize(tw));
    int th = tex->height;
    float vMax = static_cast<float>(th) / static_cast<float>(hudTextureSize(th));
    uvs[0].u = 0.0f;
    uvs[0].v = 0.0f;
    uvs[1].u = uMax;
    uvs[1].v = 0.0f;
    uvs[2].u = 0.0f;
    uvs[2].v = vMax;
    uvs[3].u = uMax;
    uvs[3].v = vMax;
    gVramPool.uploadTexTable(tex->table);
    useStripTexture(tex->table->entries);
    changeTextureVariant(reinterpret_cast<TexSlot *>(tex->table), variant + 1);
    submitHudStrip(reinterpret_cast<float *>(verts), 0, 0, reinterpret_cast<float *>(uvs), 4);
}

} // namespace gt2k_menu

void projectReplayPoint(ReplayMapTransform *map, float x, float y, float *outX, float *outY) {
    float angle = map->degrees * 3.1415927f / 180.0f;
    float sine = raceSine(angle);
    float cosine = raceCosine(angle);
    float oldX = x;
    x = oldX * sine - y * cosine;
    y = oldX * cosine + y * sine;
    x -= map->originX;
    y -= map->originY;
    x *= map->scale;
    y *= map->scale;
    *outX = x;
    *outY = y;
}
