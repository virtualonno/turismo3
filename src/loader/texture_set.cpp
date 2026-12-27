#include "ee_hw.h"
#include "loader/texture_set.h"


// Multimedia instructions with no C++ equivalent.
#define MMI_PEXTLW(out, a, b) EE_PEXTLW(out, a, b)
#define MMI_PEXTLB_ZERO(out, a) EE_PEXTLB_ZERO(out, a)
#define MMI_PEXTLH_ZERO(out, a) EE_PEXTLH_ZERO(out, a)
#define MMI_PMULTH(out, a, b) EE_PMULTH(out, a, b)
#define MMI_PMADDH(out, a, b) EE_PMADDH(out, a, b)
#define MMI_PSRLW(out, a, shift) EE_PSRLW(out, a, shift)
#define MMI_PPACH_ZERO(out, a) EE_PPACH_ZERO(out, a)
#define MMI_PPACB_ZERO(out, a) EE_PPACB_ZERO(out, a)

namespace pdistd {

TextureSet *TextureSet::relocateVram(unsigned int vramAddress) {
    unsigned int base = vramAddress >> 6;
    int delta = (int)base - (int)baseBlock;
    if (delta == 0)
        return this;

    baseBlock = base;
    int i;
    for (i = 0; i < texCount; ++i) {
        textures[i].tex0.TBP0 = (int)textures[i].tex0.TBP0 + delta;
        textures[i].tex0.CBP = (int)textures[i].tex0.CBP + delta;
        int mxl = textures[i].tex1.MXL;
        if (mxl > 0) {
            textures[i].miptbp1.TBP0 = (int)textures[i].miptbp1.TBP0 + delta;
            textures[i].miptbp1.TBP1 = (int)textures[i].miptbp1.TBP1 + delta;
            textures[i].miptbp1.TBP2 = (int)textures[i].miptbp1.TBP2 + delta;
            if (mxl >= 4) {
                textures[i].miptbp2.TBP0 = (int)textures[i].miptbp2.TBP0 + delta;
                textures[i].miptbp2.TBP1 = (int)textures[i].miptbp2.TBP1 + delta;
                textures[i].miptbp2.TBP2 = (int)textures[i].miptbp2.TBP2 + delta;
            }
        }
    }

    if (transfers) {
        for (i = 0; i < transferCount; ++i)
            transfers[i].dbp += delta;
    }

    return this;
}

TextureSet *TextureSet::relocatePointers() {
    int delta = (unsigned int)this - (unsigned int)self;
    if (!delta)
        return this;
    self = this;
    RELOCATE_PTR(reserved);
    RELOCATE_PTR(textures);
    if (transfers) {
        REBASE(transfers);
        for (int i = 0; i < transferCount; ++i)
            REBASE(transfers[i].pixels);
    }
    if (extraTable) {
        REBASE(extraTable);
        void **entry = extraTable;
        // The extra table starts with its entry count.
        int count = (int)*entry++;
        while (count--) {
            RELOCATE_PTR(*entry);
            ++entry;
        }
    }
    if (animSet) {
        REBASE(animSet);
        animSet->relocate(delta);
    }
    return this;
}

void PaletteAnim::reset() {
    elapsed = 0.0f;
    direction = 1;
    blendWeight = 1.0f;
    curKey = 0;
    nextKey = keyCount > 0;
    playState = 0;
    if (keys[0].duration < elapsed)
        playState = 1;
}

} // namespace pdistd

// Mix the two current keys' palettes into the destination. Weights are 12-bit
// fractions repeated across each word so one multiply covers all four channels.
// The loads and the store are written in the same sequence as the multimedia
// operations.
void blendPalette(unsigned int stateAddress) {
    pdistd::PaletteAnim *anim = (pdistd::PaletteAnim *)stateAddress;
    if (!anim->dirty)
        return;
    int weight = (int)(anim->blendWeight * 4096.0f);
    int inverse = 4096 - weight;
    unsigned int *dst = anim->destPalette;
    unsigned int *from = anim->keys[anim->curKey].colors;
    unsigned int *to = anim->keys[anim->nextKey].colors;
    u_long128 fromWeight, toWeight;
    MMI_PEXTLW(fromWeight, weight, weight);
    MMI_PEXTLW(toWeight, inverse, inverse);
    MMI_PEXTLW(fromWeight, fromWeight, fromWeight);
    MMI_PEXTLW(toWeight, toWeight, toWeight);
    for (int i = 0; i < anim->colorCount; ++i) {
        unsigned int color, other;
        ++from;
        __asm__ volatile("lw %0, %1" : "=r"(color) : "m"(from[-1]));
        ++to;
        __asm__ volatile("lw %0, %1" : "=r"(other) : "m"(to[-1]));
        MMI_PEXTLB_ZERO(color, color);
        MMI_PEXTLH_ZERO(color, color);
        MMI_PEXTLB_ZERO(other, other);
        MMI_PEXTLH_ZERO(other, other);
        MMI_PMULTH(color, color, fromWeight);
        MMI_PMADDH(color, other, toWeight);
        MMI_PSRLW(color, color, 12);
        MMI_PPACH_ZERO(color, color);
        MMI_PPACB_ZERO(color, color);
        ++dst;
        __asm__ volatile("sw %1, %0" : "=m"(dst[-1]) : "r"(color));
    }
    anim->dirty = 0;
}

namespace pdistd {

inline void PaletteAnimSet::update() {
    if (!anims)
        return;
    for (int i = 0; i < count; ++i)
        blendPalette((unsigned int)&anims[i]);
}

void TextureSet::updatePaletteAnims() {
    if (animSet)
        animSet->update();
}

} // namespace pdistd
