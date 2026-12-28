#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_buffer.h"
#include "core/graphics/pgl_display.h"
#include <eekernel.h>
#include <libgraph.h>

/* Reserves an IMAGE transfer, which waits for path 3 to go idle. */
static inline void *appendImagePacket(PglState *state, int qwc) {
    unsigned int *tag = state->packet;
    if (qwc) {
        tag[0] = DMA_CNT | qwc;
        tag[1] = 0;
        tag[2] = 0;
        tag[3] = VIF_DIRECTHL | qwc;
        state->packet = tag + (qwc * 4 + 4);
    }
    return tag + 4;
}

/* Sends image data from where it lies instead of copying it into the packet. */
#define APPEND_IMAGE_REFERENCE(state, data, qwc) do { \
        unsigned int *tag = (state)->packet; \
        tag[0] = DMA_REF | (qwc); \
        tag[1] = (unsigned int)(data) & 0x0fffffff; \
        tag[2] = 0; \
        tag[3] = VIF_DIRECTHL | (qwc); \
        (state)->packet = tag + 4; \
    } while (0)

unsigned int setSceneFogColor(float red, float green, float blue) {
    PglState *pgl = pglContext();
    unsigned int previous = pglGetRGB();
    red = clamp(red, 0.0f, 1.0f);
    green = clamp(green, 0.0f, 1.0f);
    blue = clamp(blue, 0.0f, 1.0f);
    pgl->red = (int)(red * 255.0f);
    pgl->green = (int)(green * 255.0f);
    pgl->blue = (int)(blue * 255.0f);
    pgl->dirty |= DIRTY_FOGCOL;
    return previous;
}

extern "C" unsigned int pglFogColor(unsigned int color) {
    PglState *pgl = pglContext();
    unsigned int previous = pglGetRGB();
    pgl->red = color;
    pgl->green = color >> 8;
    pgl->blue = color >> 16;
    pgl->dirty |= DIRTY_FOGCOL;
    return previous;
}

void setSceneFogRange(float start, float end) {
    PglState *pgl = pglContext();
    pgl->fogNear = start;
    pgl->fogFar = end;
    start = maximum(start, 0.0f);
    end = clamp(end * 255.0f, 0.0f, 255.0f);
    pgl->viewportMin[3] = start;
    pgl->viewportScale[3] = 255.0f - end;
    pgl->viewportOffset[3] = end + 0.1f;
}

extern "C" void pglTexImage(int level, unsigned int base, int format, int stride) {
    PglState *pgl = pglContext();
    switch (level) {
    case 0:
        pgl->image.TBP0 = base >> 6;
        pgl->image.TBW = stride >> 6;
        pgl->image.PSM = format;
        pglUpdateTextureAlpha(pgl);
        pgl->dirty |= DIRTY_TEX0;
        break;
    case 1:
        pgl->lowLevels.firstBase = base >> 6;
        pgl->lowLevels.firstWidth = stride >> 6;
        pgl->dirty |= DIRTY_MIPTBP1;
        break;
    case 2:
        pgl->lowLevels.secondBase = base >> 6;
        pgl->lowLevels.secondWidth = stride >> 6;
        pgl->dirty |= DIRTY_MIPTBP1;
        break;
    case 3:
        pgl->lowLevels.thirdBase = base >> 6;
        pgl->lowLevels.thirdWidth = stride >> 6;
        pgl->dirty |= DIRTY_MIPTBP1;
        break;
    case 4:
        pgl->highLevels.firstBase = base >> 6;
        pgl->highLevels.firstWidth = stride >> 6;
        pgl->dirty |= DIRTY_MIPTBP2;
        break;
    case 5:
        pgl->highLevels.secondBase = base >> 6;
        pgl->highLevels.secondWidth = stride >> 6;
        pgl->dirty |= DIRTY_MIPTBP2;
        break;
    case 6:
        pgl->highLevels.thirdBase = base >> 6;
        pgl->highLevels.thirdWidth = stride >> 6;
        pgl->dirty |= DIRTY_MIPTBP2;
        break;
    }
}

extern "C" void pglTexSize(int width, int height) {
    PglState *pgl = pglContext();
    int tw, th;
    for (tw = 1; tw < 10 && (1 << tw) < width; ++tw)
        ;
    for (th = 1; th < 10 && (1 << th) < height; ++th)
        ;
    pgl->image.TW = tw;
    pgl->image.TH = th;
    pgl->dirty |= DIRTY_TEX0;
}

extern "C" void pglTexEnv(int mode) {
    PglState *pgl = pglContext();
    pgl->image.TFX = mode;
    pgl->dirty |= DIRTY_TEX0;
}

extern "C" void pglTexParameter(int parameter, int value) {
    PglState *pgl = pglContext();
    switch (parameter) {
    case PGL_TEXTURE_ALPHA:
        pgl->image.TCC = value;
        pgl->dirty |= DIRTY_TEX0;
        break;
    case PGL_TEXTURE_FUNCTION:
        pgl->image.TFX = value;
        pgl->dirty |= DIRTY_TEX0;
        break;
    case PGL_MIN_FILTER:
        pgl->filter.MMIN = value;
        pgl->dirty |= DIRTY_TEX1;
        break;
    case PGL_MAG_FILTER:
        pgl->filter.MMAG = value;
        pgl->dirty |= DIRTY_TEX1;
        break;
    case PGL_WRAP_U:
        pgl->region.WMS = value;
        pgl->dirty |= DIRTY_CLAMP;
        break;
    case PGL_WRAP_V:
        pgl->region.WMT = value;
        pgl->dirty |= DIRTY_CLAMP;
        break;
    case PGL_LOD_METHOD:
        pgl->filter.LCM = value;
        pgl->dirty |= DIRTY_TEX1;
        break;
    case PGL_MAX_LEVEL:
        pgl->filter.MXL = value;
        pgl->dirty |= DIRTY_TEX1;
        break;
    case PGL_LOD_BIAS:
        pgl->filter.K = value >> 4;
        pgl->dirty |= DIRTY_TEX1;
        break;
    case PGL_LOD_SHIFT:
        pgl->filter.L = value;
        pgl->dirty |= DIRTY_TEX1;
        break;
    case 10:
        pgl->textureOption = value;
        break;
    case PGL_ALPHA_EXPANSION0:
        pgl->textureAlpha.alpha0 = value;
        pgl->dirty |= DIRTY_TEXA;
        break;
    case PGL_ALPHA_EXPANSION1:
        pgl->textureAlpha.alpha1 = value;
        pgl->dirty |= DIRTY_TEXA;
        break;
    case PGL_BLACK_EXPANSION:
        pgl->textureAlpha.expandBlack = value;
        pgl->dirty |= DIRTY_TEXA;
        break;
    }
}

extern "C" void pglTexRegion(int axis, int min, int max) {
    PglState *pgl = pglContext();
    switch (axis) {
    case PGL_AXIS_U:
        pgl->region.MINU = min;
        pgl->region.MAXU = max;
        pgl->dirty |= DIRTY_CLAMP;
        break;
    case PGL_AXIS_V:
        pgl->region.MINV = min;
        pgl->region.MAXV = max;
        pgl->dirty |= DIRTY_CLAMP;
        break;
    }
}

extern "C" void pglTexFlush() {
    PglState *pgl = pglContext();
    pgl->dirty |= DIRTY_TEXFLUSH;
}

extern "C" void pglClutLoad(int mode) {
    PglState *pgl = pglContext();
    switch (mode) {
    case PGL_CLUT_TEXTURE:
        pgl->clut.PSM = pgl->image.PSM;
        pgl->clut.CSA = pgl->image.CSA;
        break;
    case PGL_CLUT_16:
        pgl->clut.PSM = GS_PSMT4;
        pgl->clut.CSA = pgl->image.CSA;
        break;
    case PGL_CLUT_256:
        pgl->clut.PSM = GS_PSMT8;
        pgl->clut.CSA = pgl->image.CSA;
        break;
    case PGL_CLUT_FIRST_16:
        pgl->clut.PSM = GS_PSMT4;
        pgl->clut.CSA = 0;
        break;
    case PGL_CLUT_FIRST_256:
        pgl->clut.PSM = GS_PSMT8;
        pgl->clut.CSA = 0;
        break;
    }
    pgl->dirty |= DIRTY_TEX0 | DIRTY_TEX2;
}

/* A 24-bit palette leaves alpha to the fragment color. */
extern "C" void pglUpdateTextureAlpha(PglState *state) {
    if (state->clutStorage != 1) {
        state->image.TCC = 1;
        return;
    }
    switch ((int)state->image.PSM) {
    case GS_PSMT8:
    case GS_PSMT4:
    case GS_PSMT8H:
    case GS_PSMT4HL:
    case GS_PSMT4HH:
        state->image.TCC = 0;
        break;
    default:
        state->image.TCC = 1;
        break;
    }
}

/* Selects the palette and its format, and has the GS load it to the start of the
   CLUT buffer. A 24-bit palette is stored as 32-bit entries. */
extern "C" void pglClutBase(unsigned int base, unsigned int format) {
    PglState *pgl = pglContext();
    pgl->clutStorage = format;
    if (format == SCE_GS_PSMCT24)
        format = SCE_GS_PSMCT32;
    pgl->image.CBP = base >> 6;
    pgl->clut.CBP = base >> 6;
    pgl->image.CPSM = format;
    pgl->clut.CPSM = format;
    pgl->image.CSM = 0;
    pgl->clut.CSM = 0;
    pgl->image.CSA = 0;
    pgl->image.CLD = 0;
    pgl->clut.CLD = 1;
    pglUpdateTextureAlpha(pgl);
    pgl->dirty |= DIRTY_TEX0;
}

extern "C" void pglClutOffset(int offset) {
    PglState *pgl = pglContext();
    pgl->image.CSA = offset;
    pgl->dirty |= DIRTY_TEX0;
}

extern "C" int buildTransferPacket(void *packet, const PglImageFormat *image, int x, int y,
                        int width, int height) {
    PglRegisterWrite *cursor = (PglRegisterWrite *)packet;
    int qwc = width * height;
    switch (image->fields.format) {
    case SCE_GS_PSMCT32: qwc = (qwc * 4 + 15) >> 4; break;
    case SCE_GS_PSMCT24: qwc = (qwc * 3 + 15) >> 4; break;
    case SCE_GS_PSMCT16:
    case SCE_GS_PSMCT16S: qwc = (qwc * 2 + 15) >> 4; break;
    case GS_PSMT8:
    case GS_PSMT8H: qwc = (qwc + 15) >> 4; break;
    case GS_PSMT4:
    case GS_PSMT4HL:
    case GS_PSMT4HH: qwc = (qwc + 31) >> 5; break;
    }
    PUT_REGISTER(cursor, 0x1000000000000004L, GS_REG_AD);
    PUT_REGISTER_WORDS(cursor, 0, image->bits, GS_REG_BITBLTBUF);
    PUT_REGISTER_WORDS(cursor, 0, (y << 16) | x, GS_REG_TRXPOS);
    PUT_REGISTER_WORDS(cursor, width, height, GS_REG_TRXREG);
    PUT_REGISTER(cursor, 0, GS_REG_TRXDIR);
    PUT_REGISTER(cursor, (qwc | 0x8000) | (2L << 58), 0);
    return qwc;
}

/* Queues an upload that starts once the preceding geometry has drained. The pixels
   are read from their own address when the packet runs. */
extern "C" void pglWritePixels(int base, int format, int stride, int x, int y, int width, int height,
                    const void *pixels) {
    PglState *pgl = pglContext();
    PglImageFormat image;
    image.bits = (((unsigned int)base >> 6) & 0xffff) | (((stride >> 6) & 0xff) << 16) | (format << 24);
    void *packet = appendImagePacket(pgl, 6);
    ((unsigned int *)packet)[-2] = VIF_FLUSH;
    int qwc = buildTransferPacket(packet, &image, x, y, width, height);
    APPEND_IMAGE_REFERENCE(pgl, pixels, qwc);
}

extern "C" void pglWritePixelsDirect(int base, int format, int stride, int x, int y, int width, int height,
                          const void *pixels) {
    PglRegisterWrite packet[6];
    PglImageFormat image;
    image.bits = (((unsigned int)base >> 6) & 0xffff) | (((stride >> 6) & 0xff) << 16) | (format << 24);
    int qwc = buildTransferPacket(packet, &image, x, y, width, height);
    EE_SYNC_L();
    FlushCache(0);
    pglAcquirePath(2);
    sendPathPacket(2, packet, 6);
    sendPathPacket(2, pixels, qwc);
    pglWaitForPath(2);
    pglReleasePath(2);
}

/* Reads GS memory back into pixels. The transfer reverses VIF1, so both paths
   are fenced first and the tags around it interrupt. */
extern "C" void pglReadPixels(int base, int format, int stride, int x, int y, int width, int height,
                   void *pixels) {
    PglState *pgl = pglContext();
    int previous = pgl->activePath;
    pglPath(PGL_IMAGE_PATH);
    pglFence(PGL_FENCE_JOIN);
    pglPath(PGL_LIST_PATH);
    pglFence(PGL_FENCE_JOIN);
    PglImageFormat image;
    image.bits = (((unsigned int)base >> 6) & 0xffff) | (((stride >> 6) & 0xff) << 16) |
                 (format << 24);
    unsigned int *packet = pgl->packet;
    packet[0] = DMA_IRQ | DMA_CNT | 6;
    packet[1] = 0;
    packet[2] = VIF_FLUSHA;
    packet[3] = VIF_DIRECTHL | 6;
    packet += 4;
    int qwc = pglBuildReadPacket(packet, &image, x, y, width, height);
    packet += 24;
    packet[0] = DMA_IRQ | DMA_CNT | qwc;
    /* DMA addresses scratchpad memory through bit 31. */
    unsigned int address = (unsigned int)pixels;
    unsigned int segment = address & 0x70000000;
    address &= 0x0fffffff;
    if (segment == 0x70000000)
        address |= 0x80000000;
    unsigned int command = pgl->readTag[0];
    packet[1] = address;
    packet[2] = command;
    packet[3] = pgl->readTag[1];
    packet += 4;
    pgl->packet = packet;
    pglPath(previous);
}
