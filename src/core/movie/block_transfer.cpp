#include "ee_hw.h"
#include "core/movie/macroblock.h"
#include <eetypes.h>

namespace mpeg {

inline void copyTile(volatile u_long128 *dst, const volatile u_long128 *src, int offset) {
    u_long128 a = src[offset + 0];
    u_long128 b = src[offset + 1];
    u_long128 c = src[offset + 2];
    u_long128 d = src[offset + 3];
    dst[offset + 0] = a;
    dst[offset + 1] = b;
    dst[offset + 2] = c;
    dst[offset + 3] = d;
}

#define COPY_BLOCK(dst, src) \
    do { \
        copyTile(dst, src, 0); \
        copyTile(dst, src, 4); \
        copyTile(dst, src, 8); \
        copyTile(dst, src, 12); \
        copyTile(dst, src, 16); \
        copyTile(dst, src, 20); \
    } while (0)

void loadBlock(unsigned char *dst, void *frame, int x, int y) {
    int index = (x >> 4) * macroblockHeight + (y >> 4);
    u_long128 *block = (u_long128 *)frame + index * 24;
    COPY_BLOCK((u_long128 *)dst, block);
}

/* The address of a frame macroblock; the frame is stored by columns. */
#define LOCATE_BLOCK(column, below) \
    (index = (column) * macroblockHeight, index += (below), block = base + (index + row) * 384)

/* One line of a chroma block is a doubleword. It goes through the same 128-bit
   variable as the luma lines, and the compiler has no conversion from 64 bits. */
static inline u_long128 loadLine(const unsigned char *plane, int line) {
    u_long128 quad;
    __asm__ volatile("ld %0, 0(%1)" : "=r"(quad) : "r"(&plane[line * 8]));
    return quad;
}
static inline void storeLine(unsigned char *plane, int line, int offset, u_long128 quad) {
    __asm__ volatile("sd %0, 0(%1)" : : "r"(quad), "r"(&plane[line * 16 + offset]) : "memory");
}

/* Copy lines of one frame macroblock into the prediction area, which holds two by
   two macroblocks: luma 32 bytes wide, then each chroma plane 16 wide. The line and
   right offsets count from the first of the four. */
#define COPY_LUMA_LT(first, limit, line, right) \
    for (i = (first); i < (limit); ++i) { \
        EE_LQ_OFF(quad, (u_long128 *)block + i, 0); \
        EE_SQ_MEM(quad, (u_long128 *)dst + (i + (line)) * 2 + (right)); \
    }
#define COPY_LUMA_LE(first, limit, line, right) \
    for (i = (first); i <= (limit); ++i) { \
        EE_LQ_OFF(quad, (u_long128 *)block + i, 0); \
        EE_SQ_MEM(quad, (u_long128 *)dst + (i + (line)) * 2 + (right)); \
    }
#define COPY_CHROMA_LT(first, limit, line, right) \
    for (i = (first); i < (limit); ++i) { \
        quad = loadLine(block + 256, i); \
        storeLine(dst + 1024, i, (line) * 16 + (right) * 8, quad); \
        quad = loadLine(block + 320, i); \
        storeLine(dst + 1280, i, (line) * 16 + (right) * 8, quad); \
    }
#define COPY_CHROMA_LE(first, limit, line, right) \
    for (i = (first); i <= (limit); ++i) { \
        quad = loadLine(block + 256, i); \
        storeLine(dst + 1024, i, (line) * 16 + (right) * 8, quad); \
        quad = loadLine(block + 320, i); \
        storeLine(dst + 1280, i, (line) * 16 + (right) * 8, quad); \
    }

/* Loads the macroblocks that a vector in half pixels reaches from (x, y): a second
   column when it moves sideways, and lines of the next row when it moves down. */
void loadReference(unsigned char *dst, void *frame, int x, int y, int dx, int dy) {
    int left = x + (dx >> 1);
    int top = y + (dy >> 1);
    int chromaLine = (y + (dy >> 2)) & 7;
    int column = left >> 4;
    int line = top & 15;
    int row = top >> 4;
    unsigned char *base = (unsigned char *)frame;
    unsigned char *block;
    u_long128 quad;
    int index;
    int i;
    if (dx == 0) {
        if (dy == 0) {
            LOCATE_BLOCK(column, 0);
            COPY_LUMA_LT(0, 16, 0, 0);
            COPY_CHROMA_LT(0, 8, 0, 0);
        } else {
            LOCATE_BLOCK(column, 0);
            COPY_LUMA_LT(line, 16, 0, 0);
            COPY_CHROMA_LT(chromaLine, 8, 0, 0);
            LOCATE_BLOCK(column, 1);
            COPY_LUMA_LE(0, line, 16, 0);
            COPY_CHROMA_LE(0, chromaLine, 8, 0);
        }
    } else {
        if (dy == 0) {
            LOCATE_BLOCK(column, 0);
            COPY_LUMA_LT(0, 16, 0, 0);
            COPY_CHROMA_LT(0, 8, 0, 0);
            LOCATE_BLOCK(column + 1, 0);
            COPY_LUMA_LT(0, 16, 0, 1);
            COPY_CHROMA_LT(0, 8, 0, 1);
        } else {
            LOCATE_BLOCK(column, 0);
            COPY_LUMA_LT(line, 16, 0, 0);
            COPY_CHROMA_LT(chromaLine, 8, 0, 0);
            LOCATE_BLOCK(column, 1);
            COPY_LUMA_LE(0, line, 16, 0);
            COPY_CHROMA_LE(0, chromaLine, 8, 0);
            LOCATE_BLOCK(column + 1, 0);
            COPY_LUMA_LT(line, 16, 0, 1);
            COPY_CHROMA_LT(chromaLine, 8, 0, 1);
            LOCATE_BLOCK(column + 1, 1);
            COPY_LUMA_LE(0, line, 16, 1);
            COPY_CHROMA_LE(0, chromaLine, 8, 1);
        }
    }
}

void storeBlock(unsigned char *src, void *frame, int x, int y) {
    int index = (x >> 4) * macroblockHeight + (y >> 4);
    u_long128 *block = (u_long128 *)frame + index * 24;
    COPY_BLOCK(block, (u_long128 *)src);
}

} // namespace mpeg
