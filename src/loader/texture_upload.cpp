#include "core/graphics/text_state.h"
#include "loader/texture_set.h"
#include "loader/display.h"
#include <eekernel.h>

namespace pdistd {

inline void PaletteAnimSet::reset() {
    if (!anims)
        return;
    for (int i = 0; i < count; ++i) {
        anims[i].reset();
        anims[i].dirty = 1;
        blendPalette((unsigned int)&anims[i]);
    }
}

void TextureSet::resetPaletteAnims() {
    if (animSet)
        animSet->reset();
}

void PaletteAnimSet::relocate(int delta) {
    if (!anims)
        return;
    REBASE(anims);
    for (int i = 0; i < count; ++i) {
        RELOCATE_PTR(anims[i].destPalette);
        if (anims[i].keys) {
            REBASE(anims[i].keys);
            PaletteAnim &anim = anims[i];
            for (int j = 0; j < anim.keyCount; ++j)
                RELOCATE_PTR(anim.keys[j].colors);
        }
        anims[i].reset();
        anims[i].dirty = 0;
    }
}

void TextureSet::uploadTransfers() {
    unsigned char header[96];
    Display::waitPacket();
    for (int i = 0; i < transferCount; ++i) {
        TextureTransfer *xfer = &transfers[i];
        int qwc = Display::buildTextureUpload(header, &xfer->dbp, 0, 0, xfer->width, xfer->height);
        FlushCache(0);
        Display::lockChannel(2);
        Display::sendDma(2, header, 6);
        Display::sendDma(2, xfer->pixels, qwc);
        Display::unlockChannel(2);
    }
    Display::syncDma(2);
}

// Load the texture into the drawing context and mark the registers it changed.
void TextureEntry::bind() {
    typedef unsigned long long Register;
    Display::Context *ctx = DISPLAY_CONTEXT;
    Register newTex0 = *(Register *)&tex0;
    Register newTex1 = *(Register *)&tex1;
    Register newClamp = clamp;
    Register dirty = ctx->dirty;
    if (textState.callbackEnabled) {
        newTex0 &= ~textState.tex0Mask;
        newTex0 |= ctx->draw[10] & textState.tex0Mask;
        newTex1 &= ~textState.tex1Mask;
        newTex1 |= ctx->draw[9] & textState.tex1Mask;
        newClamp &= ~textState.clampMask;
        newClamp |= ctx->draw[7] & textState.clampMask;
    }
    ctx->draw[7] = newClamp;
    ctx->draw[9] = newTex1;
    ctx->draw[10] = newTex0 & ~(7ULL << 61);
    dirty |= 0x6800680;
    if (newTex0 >> 61) {
        // A palette load from a non-zero entry goes through the 8-bit format.
        if ((newTex0 >> 56) & 0x1f) {
            const Register fields = (31ULL << 56) | (63ULL << 20); // CSA and PSM
            const Register psmT8 = 0x13ULL << 20;
            Register keep;
            __asm__("nor %0, %1, $0" : "=r"(keep) : "r"(fields));
            newTex0 &= keep;
            newTex0 |= psmT8;
        }
        ctx->draw[8] = newTex0;
        dirty |= 0x1000100;
    }
    int levels = newTex1 & 0x1c;
    if (levels) {
        // Bias the mipmap distance, a signed 12-bit value in sixteenths.
        int distance = (newTex1 >> 32) & 0xfff;
        int shift = (newTex1 >> 19) & 3;
        distance = (distance << 20) >> 16;
        distance += ctx->textureOption << shift;
        distance >>= 4;
        ctx->draw[9] = (ctx->draw[9] & ~(0xfffULL << 32)) | ((Register)(distance & 0xfff) << 32);
        dirty |= 0x8000800;
        ctx->draw[11] = *(Register *)&miptbp1;
        if ((unsigned int)levels > 12) {
            ctx->draw[12] = *(Register *)&miptbp2;
            dirty |= 0x10001000;
        }
    }
    ctx->dirty = dirty;
}

} // namespace pdistd
