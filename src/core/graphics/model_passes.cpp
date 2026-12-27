#include "ps2_hw.h"
#include "core/graphics/model_resource.h"
#include "core/graphics/model_render.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_project.h"
#include "core/graphics/pgl_vu.h"
#include "core/graphics/texture_channels.h"
#include "core/graphics/vram.h"
#include "core/graphics/wheel_layout.h"

float billboardDirection[4] __attribute__((aligned(16), section(".bss"))) = {0.0f};

#define REBASE(type, ptr) do { (ptr) = (type)((char *)(ptr) + delta); } while (0)
#define REBASE_BYTES(ptr) do { if (ptr) (ptr) += delta; } while (0)

void ModelPassHeader::fixup() {
    if (!this) return;
    int delta = (char *)this - (char *)base;
    base = this;
    REBASE_BYTES(data);
    if (passes) {
        REBASE(BillboardList **, passes);
        for (int i = 0; i < count; ++i)
            if (passes[i]) REBASE(BillboardList *, passes[i]);
    }
    if (texture) {
        REBASE(TexSlot *, texture);
        relocateTexture(texture);
    }
    if (materials) {
        REBASE(ModelMaterial *, materials);
        for (int i = 0; i < materialCount; ++i)
            REBASE_BYTES(materials[i].data);
    }
    if (shapes) {
        REBASE(BillboardShape *, shapes);
        for (int i = 0; i < shapeCount; ++i) {
            if (shapes[i].texCoords) REBASE(char *, shapes[i].texCoords);
            REBASE_BYTES(shapes[i].colors);
        }
    }
    if (packets) {
        REBASE(ModelPacket **, packets);
        for (int i = 0; i < packetCount; ++i) {
            if (packets[i]) {
                REBASE(ModelPacket *, packets[i]);
                packets[i]->fixup();
            }
        }
    }
}

#undef REBASE
#undef REBASE_BYTES

extern "C" {
void initializePreviewChannels(ModelPassHeader *asset) {
    if (asset && asset->texture) initializeModelChannels(asset->texture);
}

void updatePreviewChannels(ModelPassHeader *asset, int id, float step) {
    if (asset && asset->texture) updateModelChannels(asset->texture, step, id);
}
}

void prepareWheelTexture(WheelAsset *asset) {
    if (asset && asset->payload) updateModelPaletteBlends((unsigned)asset->payload);
}

extern "C" void decrementPreviewChannels(ModelPassHeader *asset, int id) {
    if (asset && asset->texture) decrementModelChannels(asset->texture, id);
}

static inline float inverseLength(float squared) {
    return ee_rsqrt_s_inv(squared, 1.0f);
}

// Billboards turn about the vertical axis only: the strip direction is the
// horizontal vector perpendicular to the view axis, at unit length.
void beginAlternatePass(ModelPassHeader *model) {
    if (model) {
        pglEnable(PGL_CLIP);
        pglDisable(PGL_CULL_FACE);
        pglEnable(PGL_TEXTURE);
        pglEnable(PGL_FOG);
        pglEnable(PGL_DEPTH_TEST);
        pglEnable(PGL_ALPHA_TEST);
        pglDisable(PGL_DESTINATION_ALPHA_TEST);
        pglEnable(PGL_BLEND);
        setHudBlend(PGL_LEQUAL);
        setHudBlendAmount(PGL_EQUAL, 1.0f);
        setModelBlendMode(PGL_COLOR_ONLY);
        pglAlphaFunc(PGL_BLEND_ALPHA, 0.0f);
        VU_WAIT();
        VU0_VMR32_XYZW(5, 0);
        pgluLoadModelMatrix();
        VU0_VMR32_XYZW(6, 5);
        VU_INVERT_RIGID();
        VU_ROTATE(5, 20, 21, 22, 5);
        VU0_VOPMULA_XYZ(6, 5);
        VU0_VOPMSUB_XYZ(7, 5, 6);
        VU_STORE(7, billboardDirection);
        float scale = inverseLength(billboardDirection[0] * billboardDirection[0] +
                                    billboardDirection[2] * billboardDirection[2]);
        billboardDirection[0] *= scale;
        billboardDirection[2] *= scale;
        gVramPool.uploadTexTable((TexTable *)model->texture);
        pgluSetStripMode((int)applyStripState);
        setPglTextureTable((unsigned)model->texture->entries);
        setPglMaterialTable((unsigned)model->materials);
    }
}

void endAlternatePass(ModelPassHeader *) {
    pglDisable(PGL_TEXTURE);
    pglDisable(PGL_FOG);
    pglDisable(PGL_BLEND);
    setModelBlendMode(PGL_KEEP);
}

// A high-bit index interrupts the billboard run with a prebuilt strip list.
void drawAlternateParts(ModelPassHeader *model, int part) {
    if (!model || part >= model->count) return;
    BillboardList *list = model->passes[part];
    if (!list) return;
    BillboardEntry *entry = list->entries;
    unsigned short state = 0;
    int drawing = 0;
    for (int i = 0; i < list->count; ++i, ++entry) {
        int index = entry->index;
        if (index & 0x8000) {
            if (drawing) {
                endHudStrips();
                drawing = 0;
            }
            state = 0;
            index &= ~0x8000;
            pgluCallTstrip(&model->packets[index]->list);
        } else {
            BillboardShape *shape = &model->shapes[index];
            if (state != entry->state) {
                if (drawing) {
                    endHudStrips();
                    drawing = 0;
                }
                applyStripState(entry->state);
                state = entry->state;
            }
            float *v = allocateHudVertices(3);
            v[9] = entry->x + billboardDirection[0] * shape->halfWidth;
            v[10] = entry->y;
            v[11] = entry->z + billboardDirection[2] * shape->halfWidth;
            v[3] = entry->x - billboardDirection[0] * shape->halfWidth;
            v[4] = entry->y;
            v[5] = entry->z - billboardDirection[2] * shape->halfWidth;
            v[6] = v[9];
            v[7] = v[10] + shape->height;
            v[8] = v[11];
            v[0] = v[3];
            v[1] = v[4] + shape->height;
            v[2] = v[5];
            if (!drawing) {
                beginHudStrips();
                drawing = 1;
            }
            drawModelStrip(v, 0, shape->colors, shape->texCoords, 4);
        }
    }
    if (drawing) endHudStrips();
}

void drawAlternatePasses(ModelPassHeader *model) {
    if (model) {
        beginAlternatePass(model);
        for (int i = 0; i < model->count; ++i)
            drawAlternateParts(model, i);
        endAlternatePass(model);
    }
}
