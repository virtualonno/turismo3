#ifndef CORE_GRAPHICS_PGL_PACKET_H
#define CORE_GRAPHICS_PGL_PACKET_H

#include "core/graphics/float_limits.h"
#include "core/graphics/pgl_state.h"

/* DMA chain tag identifiers. */
enum {
    DMA_CNT = 0x10000000, DMA_NEXT = 0x20000000, DMA_REF = 0x30000000, DMA_CALL = 0x50000000,
    DMA_RET = 0x60000000, DMA_END = 0x70000000
};
/* The interrupt bit turns a tag into a fence the DMA handler can observe. */
#define DMA_IRQ 0x80000000U

/* VIF1 commands. */
enum {
    VIF_STCYCL = 0x01000000, VIF_OFFSET = 0x02000000, VIF_BASE = 0x03000000,
    VIF_ITOP = 0x04000000, VIF_STMOD = 0x05000000, VIF_MSKPATH3 = 0x06000000,
    VIF_FLUSHE = 0x10000000, VIF_FLUSH = 0x11000000, VIF_FLUSHA = 0x13000000,
    VIF_MSCAL = 0x14000000, VIF_MSCALF = 0x15000000,
    VIF_STMASK = 0x20000000, VIF_STROW = 0x30000000, VIF_MPG = 0x4a000000,
    VIF_DIRECT = 0x50000000, VIF_DIRECTHL = 0x51000000
};
#define VIF_IRQ 0x80000000U

/* UNPACK codes for a strip at its double-buffered VU1 address. Normals and colors
   share one place, and the lengths go to the w of the texture coordinates. The
   number of vectors belongs in bits 16 to 23. */
enum {
    VIF_UNPACK_POSITIONS = 0x6800c000, VIF_UNPACK_NORMALS = 0x6800c080,
    VIF_UNPACK_TEXCOORDS = 0x7400c040, VIF_UNPACK_COLORS = 0x6e00c080,
    VIF_UNPACK_LENGTHS = 0x6200c040, VIF_UNPACK_GIF_TAG = 0x6c01c0c0,
    VIF_UNPACK_QUADWORDS = 0x6c00c000,
    /* Added to a code, it writes only what STMASK leaves open. */
    VIF_UNPACK_MASKED = 0x10000000
};

/* STMASK patterns: vertices leave each w alone, lengths write nothing else, and the
   last one takes every component from STROW. */
#define STMASK_VERTEX 0xc0c0c0c0
#define STMASK_LENGTHS 0x3f3f3f3f
#define STMASK_ROW 0x55555555

/* The tag of the vertices VU1 sends on: the count with EOP, the primitive with three
   registers to a vertex, then those registers, which are ST, RGBAQ and XYZF2. */
#define GIF_EOP 0x8000
#define GIF_THREE_REGISTERS(prim) (0x30004000 | (prim) << 15)
#define GIF_STRIP_REGISTERS 0x412
/* The tag of a packed transfer of count A+D entries that ends its packet. */
#define GIF_PACKED_AD(count) (((count) | 0x8000) | (0x8000L << 45))

/* Each stores one A+D entry and advances the cursor. */
#define PUT_REGISTER(cursor, data, address) do { \
        PglRegisterWrite *entry = (cursor)++; \
        entry->value = (data); \
        entry->reg = (address); \
    } while (0)
#define PUT_REGISTER_WORDS(cursor, low, high, address) do { \
        PglRegisterWrite *entry = (cursor)++; \
        entry->word[0] = (low); \
        entry->word[1] = (high); \
        entry->reg = (address); \
    } while (0)
/* Each fills the A+D entry at a fixed position. */
#define SET_REGISTER(place, data, address) do { \
        ((PglRegisterWrite *)(place))->value = (data); \
        ((PglRegisterWrite *)(place))->reg = (address); \
    } while (0)
#define SET_REGISTER_WORDS(place, low, high, address) do { \
        ((PglRegisterWrite *)(place))->word[0] = (low); \
        ((PglRegisterWrite *)(place))->word[1] = (high); \
        ((PglRegisterWrite *)(place))->reg = (address); \
    } while (0)

/* Transfers qwc quadwords to the GS once the preceding geometry has drained;
   an empty transfer leaves no tag. */
static inline void openPacket(PglState *state, void *packet, int qwc) {
    unsigned int *tag = (unsigned int *)packet;
    if (qwc) {
        tag[0] = DMA_CNT | qwc;
        tag[1] = 0;
        tag[2] = VIF_FLUSH;
        tag[3] = VIF_DIRECT | qwc;
        state->packet = (unsigned int *)((PglRegisterWrite *)tag + (qwc + 1));
    }
}

#endif
