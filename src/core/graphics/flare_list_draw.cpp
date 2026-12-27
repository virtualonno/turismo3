#include "ps2_hw.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/flare.h"
#include "core/graphics/pgl_packet.h"
// Each reference starts the preceding strip. Both VU buffers need the same
// four visibility samples, lane selector and RGB scale before their first run.
void drawFlareList(ReadbackStrip *strip, const PglDisplayList *list, float r, float g, float b,
                   const void *samples, int lane) {
    enum { VertexMask = 0xc0c0c0c0, FlareItop = 0x040002f7, Mscal = 0x14000000,
           UnpackSamples = 0x6e04c0cb, UnpackLane = 0x6001c0ca, UnpackRGB = 0x6801c0c9 };
    PglState *state = pglContext();
    if (state->stripTag != VertexMask) pglSetVertexMask(state, VertexMask);
    if (state->matrixDirty) pgluUpdateMatrix(state);
    int program = state->program;
    if (!program) return;
    program += 60;
    state->vertexCount += list->vertexCount;
    state->triangleCount += list->triangleCount;
    state->stripCount += list->blockCount;
    int run = 0;
    unsigned *packet;
    for (unsigned i = 0; i < list->blockCount; ++i) {
        int texture = list->blocks[i].primitive;
        if (texture) {
            TexTable *table = reinterpret_cast<TexTable *>(strip->textures[texture - 1]);
            useStripTexture(table->entries);
        }
        packet = state->packet;
        unsigned tag = DMA_REF | list->blocks[i].qwc;
        unsigned address = (unsigned)list->blocks[i].packet & 0x0fffffff;
        packet[0] = tag;
        packet[1] = address;
        packet[2] = FlareItop;
        packet[3] = run ? Mscal | run : 0;
        state->packet = packet + 4;
        run = program;
        if (i < 2) {
            packet = state->packet;
            unsigned sampleAddress = (unsigned)samples & 0x0fffffff;
            packet[0] = DMA_REF | 1;
            packet[1] = sampleAddress;
            packet[2] = 0;
            packet[3] = UnpackSamples;
            packet[4] = DMA_CNT | 1;
            packet[5] = 0;
            packet[6] = UnpackLane;
            packet[7] = lane;
            packet[8] = UnpackRGB;
            packet[9] = *(unsigned *)&r;
            packet[10] = *(unsigned *)&g;
            packet[11] = *(unsigned *)&b;
            state->packet = packet + 12;
        }
        if (!state->depthValid) {
            pglEmitMatrixAndViewport(state, 193);
            --run;
            state->depthValid = 1;
        }
        if (state->dirty & 0x000003ff00001fffL) {
            pglEmitDirtyRegisters(state, 217);
            run -= 5;
        }
    }
    if (run) {
        packet = state->packet;
        packet[0] = DMA_CNT;
        packet[1] = 0;
        packet[2] = FlareItop;
        packet[3] = Mscal | run;
        state->packet = packet + 4;
    }
}
