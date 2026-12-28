#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_packet.h"
#include "ee_hw.h"
#include "core/graphics/pgl.h"
#include "core/system/gif_packet_writer.h"

extern "C" {
void drawIndexedPass(unsigned int texture, unsigned int redFrame, unsigned int greenFrame,
                     unsigned int blueFrame, unsigned int work, unsigned int clut,
                     unsigned int indices, unsigned long scissor, int stride);

/* The GS uses the opposite order for bits 3 and 4 of an 8-bit CLUT index. */
void uploadIdentityClut(unsigned int base) {
    __pglFlushVertices();
    PglRegisterWrite *out = (PglRegisterWrite *)pglAppendImagePacket(70);
    ((unsigned int *)out)[-2] = VIF_FLUSH;
    PUT_REGISTER(out, 0x1000000000000004L, GS_REG_AD);
    PUT_REGISTER_WORDS(out, 0, ((base >> 6) & 0x3fff) | 0x10000, GS_REG_BITBLTBUF);
    PUT_REGISTER_WORDS(out, 0, 0, GS_REG_TRXPOS);
    PUT_REGISTER_WORDS(out, 16, 16, GS_REG_TRXREG);
    PUT_REGISTER(out, 0, GS_REG_TRXDIR);
    PUT_REGISTER(out, 0x0800000000008040L, 0);
    unsigned char *color = (unsigned char *)out;
    for (int i = 0; i < 256; ++i, color += 4) {
        int value = (i & 0xe7) | ((i & 8) << 1) | ((i & 16) >> 1);
        color[0] = value;
        color[1] = value;
        color[2] = value;
        color[3] = value;
    }
}

void prepareIndexedPass(unsigned int redFrame, unsigned int greenFrame, unsigned int blueFrame,
                        int width, int height, unsigned int work) {
    PglState *pgl = pglContext();
    int texture = (int)pgl->image.TBP0 << 6;
    int stride = pgl->frame.fields.stride;
    unsigned long scissor = (((unsigned long)height - 1) << 48) | (((unsigned long)width - 1) << 16);
    unsigned int clut = work + 6144, indices = work + 6400;
    uploadIdentityClut(clut);
    pglLoadPaletteIndices(indices);
    drawIndexedPass(texture, redFrame, greenFrame, blueFrame, work, clut, indices, scissor, stride);
}

/* Install the two GS contexts used by the indexed-color pass. */
static inline void writeIndexedDrawState(unsigned int frame, unsigned long scissor) {
    PglState *pgl = pglContext();
    unsigned int *tag = pgl->packet;
    tag[0] = DMA_CNT | 20;
    tag[1] = 0;
    tag[2] = VIF_MSKPATH3 | 0x8000;
    tag[3] = 0;
    tag[4] = 0;
    tag[5] = 0;
    tag[6] = VIF_FLUSHA;
    tag[7] = VIF_DIRECTHL | 19;
    PglRegisterWrite *out = (PglRegisterWrite *)(tag + 8);
    PUT_REGISTER(out, GIF_PACKED_AD(18), GS_REG_AD);
    PUT_REGISTER(out, 0x0fff00000fff0000L, GS_REG_SCISSOR_1);
    PUT_REGISTER(out, scissor, GS_REG_SCISSOR_2);
    PUT_REGISTER(out, (frame & 511) | 0x00ffffff00010000L, GS_REG_FRAME_1);
    PUT_REGISTER(out, 0x800000008000L, GS_REG_XYOFFSET_1);
    PUT_REGISTER(out, 0x3f8000000000L, GS_REG_XYOFFSET_2);
    PUT_REGISTER(out, 0x8000000068L, GS_REG_ALPHA_1);
    PUT_REGISTER(out, 1, GS_REG_PRMODECONT);
    PUT_REGISTER(out, 0, GS_REG_CLAMP_2);
    PUT_REGISTER(out, 1, GS_REG_TEX1_1);
    PUT_REGISTER(out, 1, GS_REG_TEX1_2);
    PUT_REGISTER(out, 0x31002, GS_REG_TEST_1);
    PUT_REGISTER(out, 0x31002, GS_REG_TEST_2);
    PUT_REGISTER(out, 0x101000000L, GS_REG_ZBUF_1);
    PUT_REGISTER(out, 0x101000000L, GS_REG_ZBUF_2);
    PUT_REGISTER(out, 0, GS_REG_PABE);
    PUT_REGISTER(out, 0, GS_REG_FBA_1);
    PUT_REGISTER(out, 0, GS_REG_FBA_2);
    PUT_REGISTER(out, 0x80000000UL, GS_REG_RGBAQ);
    pgl->packet = (unsigned int *)out;
}

/* The parameters of the VU1 program that repeats the pass over each page. */
struct IndexedPassHeader {
    int packetStart, packetEnd, packetPairs, oddPages;
    int clutEntry, redEntry, blueEntry, greenEntry;
    int texture, textureHigh, lastPage;
    unsigned char textureQwordRest[4];
    int redFrame, redFrameHigh;
    unsigned char redQwordRest[8];
    int greenFrame, greenFrameHigh;
    unsigned char greenQwordRest[8];
    int blueFrame, blueFrameHigh;
    unsigned char blueQwordRest[8];
};

/* Copies the 8 columns of a page through one channel. */
#define PUT_INDEXED_COLUMNS(writer, first, firstPlace, second, secondPlace, \
                            third, thirdPlace, fourth, fourthPlace) \
    for (i = 0; i < 8; i++) { \
        int place = ((i >> 2) << 24) | ((i & 3) << 8); \
        (writer).putPair((unsigned int)((i << 8) + (first)), place + (firstPlace)); \
        (writer).putPair((unsigned int)((i << 8) + (second)), place + (secondPlace)); \
        (writer).putPair((unsigned int)((i << 8) + (third)), place + (thirdPlace)); \
        (writer).putPair((unsigned int)((i << 8) + (fourth)), place + (fourthPlace)); \
    }

/* Adds one work page to a frame through the palette of indices. The GS orders
   the blocks of a page along this curve. */
#define PUT_INDEXED_BLOCKS(writer, entry, page, texture) \
    (writer).beginImageTag(prim | 1 << 9); \
    entry = (writer).putRegister(GS_REG_FRAME_1 + 1, 0x00ffffff00000000L); \
    (writer).beginListTag(6, 0x53d3f7, 8); \
    for (i = 0; i < 8; i++) { \
        int block = (i & 1) | ((i & 2) << 1) | ((i & 4) >> 1); \
        (writer).putPair((texture) | ((unsigned long)(((page) << 5) + (block << 2)) << 37), 0); \
        (writer).putPair(0, (unsigned int)(0x3f800000 + (i << 7))); \
        (writer).putPair(0x2000080, (unsigned int)(0x41800080 + (i << 7))); \
    }

void drawIndexedPass(unsigned int texture, unsigned int redFrame, unsigned int greenFrame,
                     unsigned int blueFrame, unsigned int work, unsigned int clut,
                     unsigned int indices, unsigned long scissor, int stride) {
    PglState *pgl = pglContext();
    texture >>= 6;
    redFrame >>= 11;
    greenFrame >>= 11;
    blueFrame >>= 11;
    work >>= 11;
    clut >>= 6;
    indices >>= 6;
    writeIndexedDrawState(work, scissor);

    unsigned int *tag = pgl->packet;
    IndexedPassHeader *header = (IndexedPassHeader *)(tag + 4);
    int redEntry, greenEntry, blueEntry;
    int i;
    GifPacketWriter writer;
    writer.reset((GifQword *)(header + 1));
    unsigned long clutTexture = ((unsigned long)clut << 37) | 0xa000000e40000000L;
    unsigned long indexTexture = indices | 0xa000000d4d304000L;
    unsigned int prim = GS_PRIM_SPRITE | GS_PRIM_TME | GS_PRIM_FST;
    writer.beginImageTag(prim);
    int clutEntry = writer.putRegister(GS_REG_TEX0_1, clutTexture);
    writer.putRegister(GS_REG_CLAMP_1, 0);
    writer.beginListTag(4, 0x53d3, 32);
    PUT_INDEXED_COLUMNS(writer, 0, 0x80008000, 0x4000080, 0x81008080,
                        0x100000, 0x80008080, 0x4100080, 0x81008100)
    PUT_INDEXED_COLUMNS(writer, 0x80, 0x82008000, 0x4000100, 0x83008080,
                        0x100080, 0x82008080, 0x4100100, 0x83008100)
    writer.beginPackedTag();
    writer.putRegister(GS_REG_CLAMP_1, 0x3f73);
    writer.beginListTag(4, 0x53d3, 16);
    PUT_INDEXED_COLUMNS(writer, 0x200040, 0x84008000, 0x42000c0, 0x85008080,
                        0x300040, 0x84008080, 0x43000c0, 0x85008100)
    PUT_INDEXED_BLOCKS(writer, redEntry, work, indexTexture)
    PUT_INDEXED_BLOCKS(writer, greenEntry, work + 1, indexTexture)
    PUT_INDEXED_BLOCKS(writer, blueEntry, work + 2, indexTexture)
    writer.endPacket();

    GifQword *listEnd = writer.end();
    int qwc = ((char *)listEnd - (char *)tag) / 16;
    unsigned int *end = (unsigned int *)listEnd;
    end[0] = VIF_MSCALF | 0x78d;
    end[1] = VIF_FLUSH;
    end[2] = 0;
    end[3] = VIF_MSKPATH3;
    end += 4;
    tag[0] = DMA_CNT | qwc;
    tag[1] = 0;
    tag[2] = 0;
    int last = writer.totalQwc + 6;
    tag[3] = ((writer.baseQwc + last) << 16) | VIF_UNPACK_QUADWORDS;

    long column = (scissor & 0xfff) >> 6, row = ((scissor >> 32) & 0xfff) >> 5;
    int columns = (((scissor >> 16) & 0xfff) >> 6) - column + 1;
    int rows = (((scissor >> 48) & 0xfff) >> 5) - row + 1;
    int pages = columns * rows;
    pgl->packet = end;
    header->packetStart = 6;
    header->packetEnd = writer.baseQwc + 6;
    header->packetPairs = (writer.totalQwc + 1) / 2;
    header->lastPage = pages - 1;
    header->oddPages = pages & 1;
    header->texture = texture | 0xa9308000;
    header->textureHigh = 0xa0000000;
    header->redFrame = redFrame | 0x40000000;
    header->redFrameHigh = 0x34800000;
    header->greenFrame = greenFrame | 0x40000000;
    header->greenFrameHigh = 0x34800000;
    header->blueFrame = blueFrame | 0x40000000;
    header->blueFrameHigh = 0x34800000;
    header->clutEntry = clutEntry;
    header->redEntry = redEntry;
    header->blueEntry = blueEntry;
    header->greenEntry = greenEntry;
    /* All that the pass sets but ALPHA. */
    pgl->dirty |= DIRTY_PABE | DIRTY_PRMODECONT | DIRTY_FRAME | DIRTY_XYOFFSET | DIRTY_FBA |
                  DIRTY_ZBUF | DIRTY_SCISSOR | DIRTY_TEST | DIRTY_CLAMP | DIRTY_TEX2 |
                  DIRTY_TEX1 | DIRTY_TEX0;
}

void setIndexedDrawState(unsigned int frame, int, unsigned long scissor) {
    writeIndexedDrawState(frame, scissor);
}

/* Keeps the color as given and with 255 scaled to 128 in red, green and blue. */
void pglColor(unsigned int color) {
    PglState *pgl = pglContext();
    pgl->color = color;
    unsigned long lanes;
    unsigned int scaled;
    __asm__ volatile("pextlb %0, $0, %2\n\t"
                     "dsll %1, %0, 7\n\t"
                     "daddu %1, %1, %0\n\t"
                     "dsrl %1, %1, 8"
                     : "=&r"(scaled), "=&r"(lanes) : "r"(color));
    unsigned int merged = 0xff000000;
    EE_PPACB_ZERO(scaled, lanes);
    color &= merged;
    __asm__ volatile("nor %0, %0, $0\n\t"
                     "and %0, %1, %0\n\t"
                     "or %0, %0, %2"
                     : "+r"(merged) : "r"(scaled), "r"(color));
    pgl->scaledColor = merged;
    if (pgl->colorMaterial)
        pglApplyColorMaterial(pgl->colorFace, pgl->colorProperty, color);
}

/* Converts four channels to bytes. Red, green and blue take the caller's scale
   and alpha takes 128; each is clamped to 0..255 and rounded to nearest. */
unsigned int pglPackColor(float red, float green, float blue, float alpha, float scale) {
    unsigned int r, g, b, a;
    __asm__ volatile("mul.s %0, %0, %5\n\t"
                     "lui %4, 0x4300\n\t"
                     "mul.s %1, %1, %5\n\t"
                     "mtc1 %4, $f1\n\t"
                     "mul.s %2, %2, %5\n\t"
                     "mtc1 $0, $f0\n\t"
                     "mul.s %3, %3, $f1\n\t"
                     "lui %4, 0x3f00\n\t"
                     "max.s %0, %0, $f0\n\t"
                     "mtc1 %4, $f1\n\t"
                     "max.s %1, %1, $f0\n\t"
                     "lui %4, 0x437f\n\t"
                     "max.s %2, %2, $f0\n\t"
                     "mtc1 %4, $f2\n\t"
                     "max.s %3, %3, $f0\n\t"
                     "add.s %0, %0, $f1\n\t"
                     "add.s %1, %1, $f1\n\t"
                     "add.s %2, %2, $f1\n\t"
                     "add.s %3, %3, $f1\n\t"
                     "min.s %0, %0, $f2\n\t"
                     "min.s %1, %1, $f2\n\t"
                     "min.s %2, %2, $f2\n\t"
                     "min.s %3, %3, $f2\n\t"
                     "cvt.w.s %0, %0\n\t"
                     "cvt.w.s %1, %1\n\t"
                     "cvt.w.s %2, %2\n\t"
                     "cvt.w.s %3, %3"
                     : "+f"(red), "+f"(green), "+f"(blue), "+f"(alpha), "=&r"(r)
                     : "f"(scale)
                     : "$f0", "$f1", "$f2");
    EE_MFC1_4(r, g, b, a, red, green, blue, alpha);
    g <<= 8;
    b <<= 16;
    a <<= 24;
    r |= g;
    r |= b;
    return r | a;
}

void pglColor4f(float r, float g, float b, float a) {
    pglColor(pglPackColor(r, g, b, a, 255.0f));
}
void pglColor3f(float r, float g, float b) {
    pglColor(pglPackColor(r, g, b, 1.0f, 255.0f));
}
void pglColor4fv(const float *v) {
    pglColor(pglPackColor(v[0], v[1], v[2], v[3], 255.0f));
}
}
