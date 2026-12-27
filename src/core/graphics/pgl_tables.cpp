#include "ps2_hw.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_vu.h"
#include "core/graphics/text_state.h"

#undef VU_SCALE
#define VU_SCALE(v, scale) VU0_VMUL_XYZW(v, v, scale)

/* Copies a material into the state, scaled by the factors a strip inherits. */
void useStripMaterial(PglMaterial *material) {
    TextState *settings = &textState;
    PglState *state = pglContext();
    VU_WAIT();
    VU_LOAD(1, material->ambient); VU_LOAD(2, material->diffuse);
    VU_LOAD(3, material->specular); VU_LOAD(4, material->emission);
    if (settings->stripEnabled && (material->factorFlags & 1)) {
        VU_LOAD(5, settings->factors); VU_LOAD(6, settings->factors + 4);
        VU_LOAD(7, settings->factors + 8); VU_LOAD(8, settings->factors + 12);
        VU_SCALE(1, 5); VU_SCALE(2, 6); VU_SCALE(3, 7); VU_SCALE(4, 8);
    }
    state->materials[0].shininess = material->shininess;
    state->lightDirty |= 4;
    VU_STORE(1, state->materials[0].ambient); VU_STORE(2, state->materials[0].diffuse);
    VU_STORE(3, state->materials[0].specular); VU_STORE(4, state->materials[0].emission);
}

/* Loads a texture's registers into the state, keeping the fields that a strip
   inherits, and marks the registers it changes. */
void useStripTexture(PglTexture *texture) {
    TextState *settings = &textState;
    PglState *state = pglContext();
    unsigned long tex0 = texture->tex0;
    unsigned long tex1 = texture->tex1;
    unsigned long clamp = texture->clamp;
    unsigned long dirty = state->dirty;
    if (settings->callbackEnabled) {
        tex0 &= ~settings->tex0Mask;
        tex0 |= state->tex0 & settings->tex0Mask;
        tex1 &= ~settings->tex1Mask;
        tex1 |= state->tex1 & settings->tex1Mask;
        clamp &= ~settings->clampMask;
        clamp |= state->clamp & settings->clampMask;
    }
    state->clamp = clamp;
    state->tex1 = tex1;
    state->tex0 = tex0 & ~(7UL << 61);
    dirty |= 0x6800680;
    if (tex0 >> 61) {
        // A palette load from a non-zero entry goes through the 8-bit format.
        if ((tex0 >> 56) & 31) {
            const unsigned long fields = (31UL << 56) | (63UL << 20); // CSA and PSM
            unsigned long keep;
            __asm__("nor %0, %1, $0" : "=r"(keep) : "r"(fields));
            tex0 &= keep;
            tex0 |= (unsigned long)GS_PSMT8 << 20;
        }
        state->tex2 = tex0;
        dirty |= 0x1000100;
    }
    int levels = tex1 & 0x1c;
    if (levels) {
        // Bias the mipmap distance, a signed 12-bit value in sixteenths.
        int distance = (tex1 >> 32) & 0xfff;
        int shift = (tex1 >> 19) & 3;
        distance = (distance << 20) >> 16;
        distance += state->textureOption << shift;
        distance >>= 4;
        state->tex1 = (state->tex1 & ~(0xfffUL << 32)) | ((unsigned long)(distance & 0xfff) << 32);
        dirty |= 0x8000800;
        state->miptbp1 = texture->miptbp1;
        if ((unsigned int)levels > 12) {
            state->miptbp2 = texture->miptbp2;
            dirty |= 0x10001000;
        }
    }
    state->dirty = dirty;
}

void resetPglMaterialTextureCache() {
    lastMaterial = 0;
    lastTexture = 0;
    alternateTextureIndex = 0;
    alternateMaterialIndex = 0;
}

PglTexture *getAlternateTextures() { return alternateTextures; }
void selectAlternateMaterial(int index) { alternateMaterialIndex = index; }

void setPglAlternateMaterials(unsigned int table) {
    alternateMaterials = (PglMaterial *)table;
    alternateMaterialIndex = 0;
    lastMaterial = 0;
}

void setPglMaterialTable(unsigned int table) {
    materialTable = (PglMaterial *)table;
    lastMaterial = 0;
}

void selectAlternateTexture(int index) { alternateTextureIndex = index; }

void setPglAlternateTextures(unsigned int table) {
    alternateTextures = (PglTexture *)table;
    alternateTextureIndex = 0;
    lastTexture = 0;
}

void setPglTextureTable(unsigned int table) {
    textureTable = (PglTexture *)table;
    lastTexture = 0;
}

void applyStripState(int flags) {
    int texture = flags & 511;
    int material = (flags >> 9) & 127;
    if (texture == 511) texture += alternateTextureIndex;
    if (texture && texture != lastTexture) {
        if (texture >= 511) {
            if (alternateTextures) useStripTexture(&alternateTextures[alternateTextureIndex]);
        } else if (textureTable) {
            useStripTexture(textureTable + texture - 1);
        }
        lastTexture = texture;
    }
    // The original checks the texture sentinel even for this seven-bit field.
    if (material == 511) material += alternateMaterialIndex;
    if (material && material != lastMaterial) {
        if (material >= 127) {
            if (alternateMaterials) useStripMaterial(&alternateMaterials[alternateMaterialIndex]);
        } else if (materialTable) {
            useStripMaterial(materialTable + material - 1);
        }
        lastMaterial = material;
    }
}

PglTexture *textureTable __attribute__((section(".sbss"), aligned(4))) = 0;
PglMaterial *materialTable __attribute__((section(".sbss"), aligned(4))) = 0;
PglTexture *alternateTextures __attribute__((section(".sbss"), aligned(4))) = 0;
PglMaterial *alternateMaterials __attribute__((section(".sbss"), aligned(4))) = 0;
static int alternateMaterialsPad __attribute__((section(".sbss"), aligned(4))) = 0;
int lastTexture __attribute__((section(".sdata"), aligned(4))) = 0;
int lastMaterial __attribute__((section(".sdata"), aligned(4))) = 0;
int alternateTextureIndex __attribute__((section(".sdata"), aligned(4))) = 0;
int alternateMaterialIndex __attribute__((section(".sdata"), aligned(4))) = 0;
