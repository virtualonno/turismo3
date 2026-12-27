#include "core/graphics/pgl.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_state.h"
#include "core/system/gif_packet_writer.h"
#include "ee_hw.h"

/* Single FPU steps. The products collect in the FPU accumulator, which the
   compiler does not track, so the steps are volatile and keep their order. */
#define MULA(a, b) EE_MULA_S(a, b)
#define MADDA(a, b) EE_MADDA_S(a, b)
#define MSUB(result, a, b) EE_MSUB_S(result, a, b)

/* The FPU converts between a float and an integer in the same register. The
   compiler keeps no int there, so the integer's bits travel as a float. */
union FloatBits {
    float value;
    int bits;
};
static inline float floatFromBits(int bits) {
    FloatBits both;
    both.bits = bits;
    return both.value;
}
static inline int bitsOfFloat(float value) {
    return ee_mfc1_s32(value);
}

/* The parameters of the VU1 program that repeats the matrix over each page. */
struct ColorMatrixHeader {
    int pad_0x00;
    int packetStart;
    int packetPairs;
    int evenPages;
    int textureEntry;
    int paletteEntry;
    unsigned char pad_0x18[8];
    int texture, textureHigh, rowStep, pad_0x2c;
    unsigned char pad_0x30[8];
    int lastColumn, lastRow;
    unsigned char pad_0x40[8];
    int corner, cornerDepth;
    unsigned char pad_0x50[8];
    int opposite, oppositeDepth;
};

/* Packs a FRAME value from a page, a width in 64-pixel units and the format and mask bits. */
#define FRAME_REGISTER(page, stride, options) (((stride) << 16) | ({ ((page) & 511) | (options); }))

/* Writes the registers shared by every page: context 1 draws into the work
   page and context 2 into the frame. */
static inline void setColorMatrixState(unsigned int frame, unsigned int stride, unsigned int work,
                                       unsigned long scissor) {
    PglState *pgl = pglContext();
    unsigned int *tag = pgl->packet;
    tag[0] = DMA_CNT | 18;
    tag[1] = 0;
    tag[2] = 0x06008000;
    tag[3] = 0;
    tag[4] = 0;
    tag[5] = 0;
    tag[6] = VIF_FLUSHA;
    tag[7] = VIF_DIRECTHL | 17;
    PglRegisterWrite *out = (PglRegisterWrite *)(tag + 8);
    PUT_REGISTER(out, GIF_PACKED_AD(16), GS_REG_AD);
    PUT_REGISTER(out, 0x0fff00000fff0000L, GS_REG_SCISSOR_1);
    PUT_REGISTER(out, scissor, GS_REG_SCISSOR_1 + 1);
    PUT_REGISTER(out, FRAME_REGISTER(work, stride, 0xff00000000000000L), GS_REG_FRAME_1);
    PUT_REGISTER(out, FRAME_REGISTER(frame, stride, 0xff00000001000000L), GS_REG_FRAME_1 + 1);
    PUT_REGISTER(out, 0x800000008000L, GS_REG_XYOFFSET_1);
    PUT_REGISTER(out, 0x3f8000000000L, GS_REG_XYOFFSET_1 + 1);
    PUT_REGISTER(out, 0x8000000068L, GS_REG_ALPHA_1);
    PUT_REGISTER(out, 1, 0x1a);
    PUT_REGISTER(out, 0, 9);
    PUT_REGISTER(out, 1, GS_REG_TEX1_1);
    PUT_REGISTER(out, 1, GS_REG_TEX1_1 + 1);
    PUT_REGISTER(out, 0x31002, GS_REG_TEST_1);
    PUT_REGISTER(out, 0x31002, GS_REG_TEST_1 + 1);
    PUT_REGISTER(out, 0x100000000L, GS_REG_ZBUF_1);
    PUT_REGISTER(out, 0x100000000L, GS_REG_ZBUF_1 + 1);
    PUT_REGISTER(out, 0, 0x49);
    pgl->packet = (unsigned int *)out;
}

/* VU1 steps the texture address with float additions. This is the negative float
   that moves the mantissa of such an address by value. */
static inline int addressStep(unsigned int value) {
    unsigned long bits = value;
    long leading;
    EE_PLZCW_NV(leading, bits);
    long shift = (leading & 31) - 7;
    long exponent = (58 - shift) << 23;
    long mantissa = ((bits << (int)shift) & 0x7fffff) | (int)0x80000000;
    return exponent | mantissa;
}

/* Copies the 8 columns of a page through one channel. */
#define PUT_CHANNEL_COLUMNS(writer, first, second, third, fourth) \
    for (i = 0; i < 8; i++) { \
        long column = (i & 3) << 8; \
        long place = ((i >> 2) << 24) + column; \
        (writer).putPair((i << 8) + (first), place + 0x80008000L); \
        (writer).putPair((i << 8) + (second), place + 0x81008080L); \
        (writer).putPair((i << 8) + (third), place + 0x80008080L); \
        (writer).putPair((i << 8) + (fourth), place + 0x81008100L); \
    }

/* UV, then XYZ without and with a drawing kick, twice. */
#define COLUMN_REGISTERS 0xffffffff53d353d3UL

extern "C" {
/* Splits the frame into its channels through the palette of indices and adds
   each one to the work page in its own color. */
void drawColorMatrix(unsigned int texture, unsigned int frame, int stride, unsigned int work,
                     unsigned int clut, unsigned int indices, unsigned long scissor,
                     unsigned int red, unsigned int green, unsigned int blue) {
    PglState *pgl = pglContext();
    int prim = GS_PRIM_SPRITE | GS_PRIM_TME | GS_PRIM_FST;
    texture >>= 11;
    frame >>= 11;
    work >>= 11;
    clut >>= 6;
    indices >>= 6;
    setColorMatrixState(frame, stride, work, scissor);

    unsigned int *tag = pgl->packet;
    ColorMatrixHeader *header = (ColorMatrixHeader *)(tag + 4);
    long i;
    GifPacketWriter writer;
    writer.reset((GifQword *)(header + 1));
    unsigned long paletteRegister = ((unsigned long)clut << 37) | 0xa000000580000000L;
    int blended = prim | GS_PRIM_ABE;
    writer.beginImageTag(prim);
    int textureEntry = writer.putRegister(GS_REG_TEX0_1, paletteRegister);
    writer.putRegister(GS_REG_RGBAQ, red);
    writer.putRegister(GS_REG_CLAMP_1, 0);
    writer.beginListTag(8, COLUMN_REGISTERS, 8);
    PUT_CHANNEL_COLUMNS(writer, 0, 0x4000080, 0x100000, 0x4100080)

    writer.beginImageTag(blended);
    writer.putRegister(GS_REG_RGBAQ, blue);
    writer.beginListTag(8, COLUMN_REGISTERS, 8);
    PUT_CHANNEL_COLUMNS(writer, 0x80, 0x4000100, 0x100080, 0x4100100)

    writer.beginImageTag(prim | GS_PRIM_ABE);
    writer.putRegister(GS_REG_RGBAQ, green);
    writer.putRegister(GS_REG_CLAMP_1, 0x3f73);
    writer.beginListTag(8, COLUMN_REGISTERS, 8);
    PUT_CHANNEL_COLUMNS(writer, 0x200040, 0x42000c0, 0x300040, 0x43000c0)

    writer.beginListTag(6, 0xffffffffff53d307UL, 8);
    int paletteEntry = writer.totalQwc;
    unsigned long workBlock = work << 5;
    unsigned long paletteTexture = indices | 0xa000000d4d304000L;
    for (i = 0; i < 8; i++) {
        /* The GS orders the blocks of a page along this curve. */
        long block = (i & 1) | ((i & 2) << 1) | ((i & 4) >> 1);
        writer.putPair(((workBlock + (block << 2)) << 37) | paletteTexture,
                       GS_PRIM_SPRITE | GS_PRIM_TME | GS_PRIM_FST | 0x200);
        writer.putPair(0, 0);
        writer.putPair(0x2000080, 0);
    }
    writer.endPacket();

    GifQword *listEnd = writer.end();
    int qwc = ((char *)listEnd - (char *)tag) / 16;
    unsigned int *end = (unsigned int *)listEnd;
    *end++ = 0x15000763;
    *end++ = VIF_FLUSH;
    *end++ = 0;
    *end++ = 0x06000000;
    tag[0] = DMA_CNT | qwc;
    tag[1] = 0;
    tag[2] = 0;
    tag[3] = ((writer.totalQwc + 6) << 16) | 0x6c00c000;

    /* The scissor's first corner in 1/16 pixels, then its page and where that page starts. */
    long x = (scissor & 0xfff) << 4;
    long y = ((scissor >> 32) & 0xfff) << 4;
    long column = x >> 10, row = y >> 9;
    long left = x & 0xfc00;
    long top = y & 0xfe00;
    long lastColumn = (((scissor >> 16) & 0xfff) >> 6) - column;
    int lastRow = (((scissor >> 48) & 0xfff) >> 5) - row;
    header->packetStart = writer.baseQwc + 6;
    header->packetPairs = (writer.totalQwc + 1) / 2;
    pgl->packet = end;
    header->corner = ((top + 0x3f80) << 16) | left;
    header->opposite = ((top + 0x4180) << 16) | (left + 128);
    header->cornerDepth = (int)(top + 0x3780) << 16;
    header->oppositeDepth = (int)(top + 0x3980) << 16;
    header->lastColumn = lastColumn;
    header->lastRow = lastRow;
    int oddColumn = lastColumn & 1;
    header->evenPages = !oddColumn && !(lastRow & 1);
    header->texture = ((texture + column + row * 10) << 5) + 0x9d308000L;
    header->rowStep = addressStep((stride - (int)lastColumn - 1) << 5);
    header->textureHigh = 0x94000000;
    header->textureEntry = textureEntry;
    header->paletteEntry = paletteEntry;
    pgl->dirty |= 0x3107fb07fbL;
}

/* Writes a 24-bit palette that stretches the levels between low and high and
   bends each channel by its tint. */
void uploadTintClut(int base, float red, float green, float blue, float low, float high) {
    __pglFlushVertices();
    PglRegisterWrite *out = (PglRegisterWrite *)pglAppendImagePacket(54);
    float offset = -low;
    float scale = low != high ? 1.0f / (high - low) : 0.0f;
    PUT_REGISTER(out, 0x1000000000000004L, GS_REG_AD);
    PUT_REGISTER_WORDS(out, 0, (((unsigned int)base >> 6) & 0x3fff) | 0x1010000, GS_REG_BITBLTBUF);
    PUT_REGISTER_WORDS(out, 0, 0, GS_REG_TRXPOS);
    PUT_REGISTER_WORDS(out, 16, 16, GS_REG_TRXREG);
    PUT_REGISTER(out, 0, GS_REG_TRXDIR);
    PUT_REGISTER(out, 0x0800000000008030L, 0);
    unsigned char *color = (unsigned char *)out;
    red = minimum(red, 1.0f);
    green = minimum(green, 1.0f);
    blue = minimum(blue, 1.0f);
    red = maximum(red, 0.0f);
    green = maximum(green, 0.0f);
    blue = maximum(blue, 0.0f);
    float level = offset * scale;
    red *= 2.0f;
    green *= 2.0f;
    blue *= 2.0f;
    float square = level * level;
    /* Each channel is level * level + tint * level - tint * square, in 0..255. The
       steps of the three channels and of the next level are interleaved by hand. */
    for (int i = 0; i < 256; color += 3) {
        ++i;
        MULA(level, level);
        /* The GS swaps bits 3 and 4 of an 8-bit CLUT index. */
        int index = (i & 0xe7) | ((i & 8) << 1) | ((i & 16) >> 1);
        float next = floatFromBits(index);
        MADDA(red, level);
        float r;
        MSUB(r, red, square);
        MULA(level, level);
        __asm__ volatile("cvt.s.w %0, %1" : "=f"(next) : "f"(next));
        MADDA(green, level);
        float g;
        MSUB(g, green, square);
        r *= 255.0f;
        next *= 1.0f / 255.0f;
        MULA(level, level);
        MADDA(blue, level);
        float b;
        MSUB(b, blue, square);
        g *= 255.0f;
        b *= 255.0f;
        level = (next + offset) * scale;
        r = minimum(r, 255.0f);
        g = minimum(g, 255.0f);
        b = minimum(b, 255.0f);
        level = minimum(level, 1.0f);
        r = maximum(r, 0.0f);
        g = maximum(g, 0.0f);
        b = maximum(b, 0.0f);
        level = maximum(level, 0.0f);
        __asm__ volatile("cvt.w.s %0, %1" : "=f"(r) : "f"(r));
        __asm__ volatile("cvt.w.s %0, %1" : "=f"(g) : "f"(g));
        __asm__ volatile("cvt.w.s %0, %1" : "=f"(b) : "f"(b));
        square = level * level;
        int redBits = bitsOfFloat(r);
        int greenBits = bitsOfFloat(g);
        color[0] = redBits;
        int blueBits = bitsOfFloat(b);
        color[1] = greenBits;
        color[2] = blueBits;
    }
}
}
