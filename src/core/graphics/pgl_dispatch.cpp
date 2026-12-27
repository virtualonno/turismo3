#include "ps2_hw.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_state.h"

extern "C" {
unsigned char hudStripsActive = 0;
int hudStripCount __attribute__((section(".sbss")));
int hudStripStart __attribute__((section(".sbss")));
int hudStripEnd __attribute__((section(".sbss")));
int hudStripIndex __attribute__((section(".sbss")));

void pglEmitMatrixAndViewport(PglState *, unsigned);
void pglEmitDirtyRegisters(PglState *, unsigned);
unsigned char stripLengths[64] __attribute__((section(".bss")));

void beginHudStrips() {
    if (!hudStripsActive) {
        hudStripsActive = 1;
        hudStripCount = 0;
        hudStripStart = 0;
        hudStripEnd = 0;
        hudStripIndex = 0;
    }
}

// Pack the strip lengths as triangle vertex counts, then run the selected VU program.
void endHudStrips() {
    PglState *state = pglContext();
    if (!hudStripsActive) return;
    hudStripsActive = 0;
    if (!hudStripCount) return;
    ++state->stripCount;
    if (state->matrixDirty) pgluUpdateMatrix(state);
    int program = state->program;
    if (!state->depthValid) {
        pglEmitMatrixAndViewport(state, 193);
        --program;
        state->depthValid = 1;
    }
    if (state->dirty & state->enabled) {
        pglEmitDirtyRegisters(state, 217);
        program -= 5;
    }
    unsigned *packet = state->packet;
    unsigned *tag = packet++;
    int prim = state->primitive | 4;
    *packet++ = 0;
    if (state->stripTag != 0x3f3f3f3f) {
        *packet++ = 0x20000000;
        *packet++ = 0x3f3f3f3f;
        state->stripTag = 0x3f3f3f3f;
    }
    *packet++ = 0x7200c040 | ((hudStripStart + 1) << 16);
    unsigned char *lengths = (unsigned char *)packet;
    *lengths++ = hudStripStart;
    for (int i = 0; i < hudStripStart; ++i)
        *lengths++ = (stripLengths[i] - 2) * 3;
    packet = (unsigned *)(((unsigned)lengths + 3) & ~3);
    *packet++ = 0x6801c0c0;
    *packet++ = hudStripCount | 0x8000;
    *packet++ = 0x30004000 | (prim << 15);
    *packet++ = 0x412;
    *packet++ = 0x14000000 | program;
    while ((unsigned)packet & 15) *packet++ = 0;
    tag[0] = 0x10000000 | ((((unsigned)packet - (unsigned)tag) >> 4) - 1);
    state->packet = packet;
}

/* UNPACK codes that zero-extend and add the double-buffer base. */
#define VIF_UNPACK_PAIRS 0x6400c000
#define VIF_UNPACK_VECTORS 0x6800c000
#define VIF_UNPACK_BYTES 0x6e00c000

/* The packet references each vertex array and unpacks it at a double-buffered
   VU1 address: positions and normals as V3-32, */
static inline unsigned int *referenceVectors(unsigned int *packet, const void *data, int quads,
                                           int address, int count) {
    packet[0] = DMA_REF | quads;
    packet[1] = (unsigned int)data & 0xfffffff;
    packet[2] = 0;
    unsigned int code = VIF_UNPACK_VECTORS | address;
    packet[3] = count << 16 | code;
    return packet + 4;
}

/* texture coordinates as V2-32, */
static inline unsigned int *referencePairs(unsigned int *packet, const void *data, int quads,
                                           int address, int count) {
    packet[0] = DMA_REF | quads;
    packet[1] = (unsigned int)data & 0xfffffff;
    packet[2] = 0;
    unsigned int code = VIF_UNPACK_PAIRS | address;
    packet[3] = count << 16 | code;
    return packet + 4;
}

/* and colors as V4-8. */
static inline unsigned int *referenceColors(unsigned int *packet, const void *data, int quads,
                                           int address, int count) {
    packet[0] = DMA_REF | quads;
    packet[1] = (unsigned int)data & 0xfffffff;
    packet[2] = 0;
    unsigned int code = VIF_UNPACK_BYTES | address;
    packet[3] = count << 16 | code;
    return packet + 4;
}

/* Positions and texture coordinates may also be 16-bit. Four halfwords hold a
   position, whose last one is unused. */
#define VIF_UNPACK_SHORT_PAIRS 0x65008000
#define VIF_UNPACK_SHORT_VECTORS 0x6d008000
/* The strip count and lengths, one byte each. */
#define VIF_UNPACK_LENGTHS 0x7200c040
#define VIF_ITOP 0x04000000
#define VIF_MSCAL 0x14000000

static inline unsigned int *referenceShortVectors(unsigned int *packet, const void *data, int quads,
                                                int address, int count) {
    packet[0] = DMA_REF | quads;
    packet[1] = (unsigned int)data & 0xfffffff;
    packet[2] = 0;
    packet[3] = count << 16 | (VIF_UNPACK_SHORT_VECTORS | address);
    return packet + 4;
}
static inline unsigned int *referenceShortPairs(unsigned int *packet, const void *data, int quads,
                                              int address, int count) {
    packet[0] = DMA_REF | quads;
    packet[1] = (unsigned int)data & 0xfffffff;
    packet[2] = 0;
    packet[3] = count << 16 | (VIF_UNPACK_SHORT_PAIRS | address);
    return packet + 4;
}

/* Fetches the cache line the packet grows into next. */
#define PREFETCH_PACKET(packet) do { \
        EE_PREF_REG_OFFSET(packet, 64); \
    } while (0)

/* Adds an array of vertices to the open batch, which holds up to 64. The array
   is one strip, or as many as lengths counts and lists. */
void appendModelStrip(float *vertices, void *normals, void *colors, void *texCoords, int count,
                      const unsigned char *lengths) {
    PglState *state = pglContext();
    if (!state->program) return;
    if (count < 3) return;
    if (count > 64) return;
    int slots = (count + 3) & ~3;
    if (hudStripCount + slots > 64) {
        endHudStrips();
        hudStripsActive = 1;
        hudStripCount = 0;
        hudStripStart = 0;
        hudStripEnd = 0;
        hudStripIndex = 0;
    }
    unsigned int *packet = state->packet;
    int address = hudStripCount, quads = slots * 3 >> 2;
    packet = referenceVectors(packet, vertices, quads, address, slots);
    if (texCoords) {
        int pairs = (count + 1) & ~1;
        address = hudStripCount + 64;
        quads = pairs >> 1;
        packet = referencePairs(packet, texCoords, quads, address, pairs);
    }
    if (colors) {
        address = hudStripCount + 128;
        quads = slots >> 2;
        packet = referenceColors(packet, colors, quads, address, slots);
    }
    if (normals && hudStripIndex) {
        address = hudStripIndex + hudStripCount;
        quads = slots * 3 >> 2;
        packet = referenceVectors(packet, normals, quads, address, slots);
    }
    state->packet = packet;
    state->vertexCount += count;
    hudStripCount += count;
    if (lengths) {
        int strips = *lengths++;
        for (int i = 0; i < strips; ++i) {
            stripLengths[hudStripStart] = lengths[i];
            state->triangleCount += lengths[i] - 2;
            ++hudStripStart;
        }
    } else {
        state->triangleCount += count - 2;
        stripLengths[hudStripStart++] = count;
    }
}

// Only a stand-alone strip owns the batch it opens.
void drawModelStrip(float *vertices, void *normals, void *colors, void *texCoords, int count) {
    if (pglContext()->activePath) return;
    if (hudStripsActive) {
        return appendModelStrip(vertices, normals, colors, texCoords, count, 0);
    } else {
        hudStripsActive = 1;
        hudStripCount = 0;
        hudStripStart = 0;
        hudStripEnd = 0;
        hudStripIndex = 0;
        appendModelStrip(vertices, normals, colors, texCoords, count, 0);
        return endHudStrips();
    }
}

/* Draws up to 21 separate triangles from arrays the packet references: 16-bit
   positions and texture coordinates, and byte colors. Normals are not sent.
   VU1 takes each triangle as a strip of three vertices. */
void drawModelTriangles(const void *vertices, const void *, const void *colors,
                        const void *texCoords, int count) {
    PglState *state = pglContext();
    if (!state->program) return;
    if (!count) return;
    int vertexCount = count * 3;
    if (vertexCount > 64) return;
    unsigned int *packet = state->packet;
    PREFETCH_PACKET(packet);
    int pairs = (vertexCount + 1) & ~1;
    ++state->stripCount;
    int size, quads = pairs * 8 >> 4;
    packet = referenceShortVectors(packet, vertices, quads, 0, pairs);
    int slots = (vertexCount + 3) & ~3;
    if (texCoords) {
        size = slots * 4;
        quads = size >> 4;
        packet = referenceShortPairs(packet, texCoords, quads, 64, slots);
    }
    if (colors) {
        size = slots * 4;
        quads = size >> 4;
        packet = referenceColors(packet, colors, quads, 128, slots);
    }
    state->packet = packet;
    PREFETCH_PACKET(packet);
    if (state->matrixDirty) pgluUpdateMatrix(state);
    int program = state->program;
    if (!state->depthValid) {
        pglEmitMatrixAndViewport(state, 193);
        --program;
        state->depthValid = 1;
    }
    if (state->dirty & state->enabled) {
        pglEmitDirtyRegisters(state, 217);
        program -= 5;
    }
    unsigned int *code = state->packet;
    unsigned int *tag = code++;
    int prim = state->primitive | 3;
    int batchVertices = count * 3;
    *code++ = 0;
    if (state->stripTag != 0x3f3f3f3f) {
        *code++ = VIF_STMASK;
        *code++ = 0x3f3f3f3f;
        state->stripTag = 0x3f3f3f3f;
    }
    *code++ = VIF_UNPACK_LENGTHS | ((count + 1) << 16);
    unsigned char *lengths = (unsigned char *)code;
    *lengths++ = count;
    for (int i = 0; i < count; ++i) *lengths++ = 3;
    code = (unsigned int *)(((unsigned int)lengths + 3) & ~3);
    /* The GIF tag the program copies ahead of its vertices. */
    *code++ = VIF_UNPACK_VECTORS | 1 << 16 | 192;
    *code++ = batchVertices | 0x8000;
    *code++ = 0x30004000 | (prim << 15);
    *code++ = 0x412;
    *code++ = VIF_ITOP | 72;
    *code++ = VIF_MSCAL | (program + 60);
    while ((unsigned int)code & 15) *code++ = 0;
    PREFETCH_PACKET(code);
    tag[0] = DMA_CNT | ((((unsigned int)code - (unsigned int)tag) >> 4) - 1);
    state->packet = code;
}


void pgluSetStripMode(int mode) {
    PglState *pgl = pglContext();
    pgl->blockCallback = (void (*)(int))mode;
}
}
