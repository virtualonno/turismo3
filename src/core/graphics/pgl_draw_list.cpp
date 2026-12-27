#include "ee_hw.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/text_state.h"

/* Fetches a cache line at or beyond the write cursor. */
#define PREFETCH_PACKET(packet, offset) do { EE_PREF_REG_OFFSET(packet, offset); } while (0)

/* Compiled out of the shipped library. */
#define CHECK_PACKET(packet) do { } while (0)

/* Stores one word of a tag as a statement of its own. */
#define PUT_WORD(packet, index, word) do { (packet)[index] = (word); } while (0)

/* Loads a doubleword that may lie at any address. */
#define LOAD_UNALIGNED(out, in) EE_LDL_LDR_MEM_NV(out, *(in))

/* The first quadword of a block: an UNPACK of three words, which are a GIF tag
   without its last word. */
struct BlockHeader {
    unsigned int unpack;
    unsigned long tag __attribute__((packed));
    unsigned int registers;
};

extern "C" {
void pglSetupDisplayListLighting(PglState *state, PglDisplayList *list);
int pglUploadLighting(PglState *state, int flags, int uploads);

/* References one block of a display list, after running program on the block
   before it. A block whose primitive flags are inherited gets a new GIF tag in
   place of its first quadword. */
void pglReferenceBlock(PglState *state, PglDisplayListBlock *block, int program) {
    TextState *settings = &textState;
    unsigned int lightProgram = state->lightProgram + state->lightProgramOffset;
    unsigned int *packet = state->packet;
    unsigned int run = program ? VIF_MSCAL | program : 0;
    unsigned int address = (unsigned int)block->packet & 0x0fffffff;
    int qwc = block->qwc;
    if (settings->callbackEnabled) {
        unsigned long tag;
        LOAD_UNALIGNED(tag, &((BlockHeader *)address)->tag);
        tag &= ~((unsigned long)settings->primMask << 47);
        tag |= (unsigned long)(state->primitive & settings->primMask) << 47;
        unsigned int reference = DMA_REF | (qwc - 1);
        unsigned int rest = address + 16;
        unsigned int code = VIF_ITOP | lightProgram;
        unsigned int next = DMA_CNT | 1;
        unsigned int unpack = VIF_UNPACK_GIF_TAG;
        CHECK_PACKET(packet);
        packet[0] = reference;
        packet[1] = rest;
        packet[2] = code;
        packet[3] = run;
        packet[4] = next;
        packet[5] = 0;
        packet[6] = 0;
        CHECK_PACKET(packet);
        packet[7] = unpack;
        CHECK_PACKET(packet);
        ((unsigned long *)packet)[4] = tag;
        ((unsigned long *)packet)[5] = tag;
        packet += 12;
    } else {
        unsigned int id = DMA_REF;
        unsigned int code = VIF_ITOP | lightProgram;
        unsigned int reference = qwc | id;
        packet[0] = reference;
        packet[1] = address;
        packet[2] = code;
        packet[3] = run;
        packet += 4;
    }
    PREFETCH_PACKET(packet, 64);
    state->packet = packet;
}

/* Draws a list whose blocks may need lighting or inherited primitive flags. */
void pglDrawList(PglDisplayList *list, int program) {
    PglState *state = pglContext();
    if (state->stripTag != STMASK_VERTEX) pglSetVertexMask(state, STMASK_VERTEX);
    if (state->matrixDirty) pgluUpdateMatrix(state);
    if (list->type) pglSetupDisplayListLighting(state, list);
    PglDisplayListBlock *block = list->blocks;
    state->vertexCount += list->vertexCount;
    state->triangleCount += list->triangleCount;
    state->stripCount += list->blockCount;
    int run = program;
    pglReferenceBlock(state, block, 0);
    if (!state->depthValid) {
        pglEmitMatrixAndViewport(state, 193);
        --run;
        state->depthValid = 1;
    }
    /* The first block is already referenced, so the loop starts past that step. */
    int remaining = list->blockCount;
    int uploads = 2;
    goto first;
next:
    pglReferenceBlock(state, block, run);
    run = program;
first:
    if (block->primitive && state->blockCallback) state->blockCallback(block->primitive);
    if (list->type) {
        uploads = pglUploadLighting(state, list->type, uploads);
        run += 60;
    }
    if (state->dirty & state->enabled) {
        pglEmitDirtyRegisters(state, 217);
        run -= 5;
    }
    ++block;
    if (--remaining) goto next;
    unsigned int *packet = state->packet;
    *packet++ = DMA_CNT;
    *packet++ = 0;
    *packet++ = VIF_ITOP | (state->lightProgram + state->lightProgramOffset);
    *packet++ = VIF_MSCAL | run;
    state->packet = packet;
}

/* Draws an unlit list whose blocks are sent as they are. */
void pglDrawSimpleList(PglDisplayList *list, int program) {
    PglState *state = pglContext();
    if (state->matrixDirty) pgluUpdateMatrix(state);
    PglDisplayListBlock *block = list->blocks;
    state->vertexCount += list->vertexCount;
    state->triangleCount += list->triangleCount;
    state->stripCount += list->blockCount;
    unsigned int *packet = state->packet;
    PREFETCH_PACKET(packet, 0);
    unsigned int tag = DMA_REF | block->qwc;
    unsigned int address = (unsigned int)block->packet & 0x0fffffff;
    unsigned int code = VIF_STMASK;
    state->stripTag = STMASK_VERTEX;
    PUT_WORD(packet, 0, tag);
    packet[1] = address;
    packet[2] = code;
    int run = program;
    PUT_WORD(packet, 3, STMASK_VERTEX);
    packet += 4;
    if (!state->depthValid) {
        state->packet = packet;
        pglEmitMatrixAndViewport(state, 193);
        packet = state->packet;
        --run;
        state->depthValid = 1;
    }
    int remaining = list->blockCount - 1;
    goto first;
next:
    {
        unsigned int source = (unsigned int)block->packet & 0x0fffffff;
        tag = DMA_REF | block->qwc;
        code = VIF_MSCAL | run;
        PUT_WORD(packet, 0, tag);
        run = program;
        packet[1] = source;
        packet[2] = code;
        packet[3] = 0;
    }
    --remaining;
    packet += 4;
    PREFETCH_PACKET(packet, 64);
first:
    if (block->primitive) state->blockCallback(block->primitive);
    if (state->dirty & state->enabled) {
        state->packet = packet;
        pglEmitDirtyRegisters(state, 217);
        packet = state->packet;
        run -= 5;
    }
    ++block;
    if (remaining) goto next;
    tag = DMA_CNT;
    code = VIF_MSCAL | run;
    PUT_WORD(packet, 0, tag);
    packet[1] = 0;
    packet[2] = code;
    packet[3] = 0;
    packet += 4;
    state->packet = packet;
}
}
