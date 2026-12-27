#include "ps2_hw.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_reflection.h"
#include "core/graphics/pgl_vu.h"

extern "C" {
void pglUpdateLighting(PglState *state);
void pglUploadReflection(PglState *state);
#define VIF_UNPACK_SCALE 0x7001c0f2

#define PACKET_PROJECTION_SCALE(state) do {                              \
        unsigned int *packet = (state)->packet;                          \
        *packet++ = DMA_CNT | 1;                                         \
        *packet++ = 0;                                                   \
        *packet++ = VIF_STMASK;                                          \
        *packet++ = STMASK_LENGTHS;                                      \
        *packet++ = VIF_UNPACK_SCALE;                                    \
        *packet++ = *(volatile unsigned int *)&(state)->projectionScale; \
        *packet++ = VIF_STMASK;                                          \
        *packet++ = STMASK_VERTEX;                                       \
        (state)->packet = packet;                                        \
        EE_PREF_REG_OFFSET(packet, 64);                                  \
    } while (0)

/* Sends the light data a display list asks for and returns how many uploads
   remain. VU1 is double-buffered, so changed lights need two. */
int pglUploadLighting(PglState *state, int flags, int uploads) {
    int scaling = (flags & 0xe0) >> 5;
    switch (flags & 0x1f) {
    case 4:
        if (state->lightDirty & LIGHT_STALE) uploads = 2;
        if (uploads) {
            pglUploadSpecularLight(state);
            --uploads;
        }
        break;
    case 1:
        if (state->lightDirty & LIGHT_STALE) uploads = 2;
        if (uploads) {
            --uploads;
            pglUpdateLighting(state);
        }
        break;
    case 2:
        if (uploads) {
            --uploads;
            pglUploadTextureProjection(state);
        }
        break;
    case 3:
        if (uploads) {
            --uploads;
            pglUploadReflection(state);
        }
        break;
    case 5:
        if (uploads) {
            pglUploadPlane(state);
            --uploads;
        }
        break;
    }
    if (scaling < 3 && scaling != 0) PACKET_PROJECTION_SCALE(state);
    return uploads;
}
}
