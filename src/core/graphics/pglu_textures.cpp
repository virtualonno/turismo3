#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/text_state.h"
#include "core/graphics/model_resource.h"
#include "core/graphics/rebase.h"
#include "core/graphics/texture_channels.h"

/* Moves the descriptors and transfer targets of a table to another GS base. */
extern "C" TexTable *pgluRemapTextures(TexTable *file, unsigned int address) {
    TexSlot *table = (TexSlot *)file;
    unsigned int base = address >> 6;
    int delta = (int)base - (int)table->page;
    if (delta == 0) return file;

    table->page = base;
    int i;
    for (i = 0; i < table->entryCount; ++i) {
        table->entries[i].image.TBP0 = (int)table->entries[i].image.TBP0 + delta;
        table->entries[i].image.CBP = (int)table->entries[i].image.CBP + delta;
        int levels = table->entries[i].filter.MXL;
        if (levels > 0) {
            table->entries[i].lowLevels.firstBase = (int)table->entries[i].lowLevels.firstBase + delta;
            table->entries[i].lowLevels.secondBase = (int)table->entries[i].lowLevels.secondBase + delta;
            table->entries[i].lowLevels.thirdBase = (int)table->entries[i].lowLevels.thirdBase + delta;
            if (levels >= 4) {
                table->entries[i].highLevels.firstBase = (int)table->entries[i].highLevels.firstBase + delta;
                table->entries[i].highLevels.secondBase = (int)table->entries[i].highLevels.secondBase + delta;
                table->entries[i].highLevels.thirdBase = (int)table->entries[i].highLevels.thirdBase + delta;
            }
        }
    }

    if (table->images) {
        for (i = 0; i < table->imageCount; ++i)
            table->images[i].base += delta;
    }
    return file;
}

/* The texture function, the filters, and for each axis the wrap mode and region. */
#define TEX0_TFX (3UL << 35)
#define TEX1_MMAG (1UL << 5)
#define TEX1_MMIN (7UL << 6)
#define CLAMP_U_FIELDS 0xfffff3UL
#define CLAMP_V_FIELDS 0xfffff00000cUL

#define INHERIT(mask, bits) do { (mask) |= (bits); } while (0)
#define OVERRIDE(mask, bits) do { (mask) &= ~(bits); } while (0)

extern "C" {
void pgluEnable(unsigned int parameter) {
    TextState *s = &textState;
    switch (parameter) {
    case PGLU_BLOCK_CALLBACK: s->callbackEnabled = 1; break;
    case PGLU_STRIP_FACTORS: s->stripEnabled = 1; break;
    case PGLU_SHADING: INHERIT(s->primMask, GS_PRIM_IIP); break;
    case PGLU_TEXTURING: INHERIT(s->primMask, GS_PRIM_TME); break;
    case PGLU_FOG: INHERIT(s->primMask, GS_PRIM_FGE); break;
    case PGLU_BLENDING: INHERIT(s->primMask, GS_PRIM_ABE); break;
    case PGLU_ANTIALIASING: INHERIT(s->primMask, GS_PRIM_AA1); break;
    case PGLU_TEXTURE_FUNCTION: INHERIT(s->tex0Mask, TEX0_TFX); break;
    case PGLU_MAG_FILTER: INHERIT(s->tex1Mask, TEX1_MMAG); break;
    case PGLU_MIN_FILTER: INHERIT(s->tex1Mask, TEX1_MMIN); break;
    case PGLU_CLAMP_U: INHERIT(s->clampMask, CLAMP_U_FIELDS); break;
    case PGLU_CLAMP_V: INHERIT(s->clampMask, CLAMP_V_FIELDS); break;
    }
}

void pgluDisable(unsigned int parameter) {
    TextState *s = &textState;
    switch (parameter) {
    case PGLU_BLOCK_CALLBACK: s->callbackEnabled = 0; break;
    case PGLU_STRIP_FACTORS: s->stripEnabled = 0; break;
    case PGLU_SHADING: OVERRIDE(s->primMask, GS_PRIM_IIP); break;
    case PGLU_TEXTURING: OVERRIDE(s->primMask, GS_PRIM_TME); break;
    case PGLU_FOG: OVERRIDE(s->primMask, GS_PRIM_FGE); break;
    case PGLU_BLENDING: OVERRIDE(s->primMask, GS_PRIM_ABE); break;
    case PGLU_ANTIALIASING: OVERRIDE(s->primMask, GS_PRIM_AA1); break;
    case PGLU_TEXTURE_FUNCTION: OVERRIDE(s->tex0Mask, TEX0_TFX); break;
    case PGLU_MAG_FILTER: OVERRIDE(s->tex1Mask, TEX1_MMAG); break;
    case PGLU_MIN_FILTER: OVERRIDE(s->tex1Mask, TEX1_MMIN); break;
    case PGLU_CLAMP_U: OVERRIDE(s->clampMask, CLAMP_U_FIELDS); break;
    case PGLU_CLAMP_V: OVERRIDE(s->clampMask, CLAMP_V_FIELDS); break;
    }
}
}

ModelPacket *ModelPacket::fixup() {
    int delta = (char *)this - (char *)list.base;
    list.base = (unsigned int)this;
    REBASE_BYTES(list.data);
    for (int i = 0; i < list.blockCount; ++i)
        REBASE(void *, list.blocks[i].packet);
    return this;
}

void *relocateTexture(void *address) {
    TexSlot *table = (TexSlot *)address;
    int delta = (char *)table - (char *)table->base;
    if (!delta) return table;
    table->base = table;
    REBASE_BYTES(table->data);
    if (table->entries) REBASE(PglTexture *, table->entries);
    if (table->images) {
        REBASE(TextureImage *, table->images);
        for (int i = 0; i < table->imageCount; ++i)
            REBASE(char *, table->images[i].pixels);
    }
    if (table->variants) {
        REBASE(int *, table->variants);
        int *cursor = table->variants;
        int count = *cursor++;
        while (--count != -1) {
            if (*cursor) REBASE(int, *cursor);
            ++cursor;
        }
    }
    if (table->channels) {
        REBASE(TextureChannels *, table->channels);
        table->channels->relocate(delta);
    }
    return table;
}

/* A variant list starts with its count. Each following word packs a CLUT
   offset, base and format below the index of the texture it recolors. */
void changeTextureVariant(TexSlot *table, int variant) {
    int *cursor = table->variants;
    if (!cursor || variant < 0) return;
    int count = *cursor++;
    if (variant >= count) return;
    unsigned long page = table->page;
    cursor = (int *)cursor[variant];
    count = *cursor++;
    count &= 0xffff;
    while (--count != -1) {
        unsigned entry = *cursor++;
        int texture = entry >> 23;
        table->entries[texture].image.CPSM = (entry >> 19) & 15;
        table->entries[texture].image.CBP = ((entry >> 5) & 0x3fff) + page;
        table->entries[texture].image.CSA = entry & 31;
    }
}
