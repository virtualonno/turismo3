#include "core/graphics/pgl.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/model_resource.h"
#include "core/graphics/texture_channels.h"
#include <eekernel.h>

/* A REF tag streams the image after the six setup quadwords. */
#define REFERENCE_PIXELS(state, pixels, count) do { \
        unsigned *ref = (state)->packet; \
        ref[0] = 0x30000000 | (count); \
        ref[1] = (unsigned)(pixels) & 0x0fffffff; \
        ref[2] = 0; \
        ref[3] = VIF_DIRECTHL | (count); \
        (state)->packet = ref + 4; \
    } while (0)

extern "C" {
void pglAcquirePath(int path);
void pglReleasePath(int path);
void pglWaitForPath(int);
void flushTexturePath();
void sendPathPacket(int path, const void *data, int qwc);

void pgluLoadTextures(TexTable *table) {
    PglState *state = pglContext();
    for (int i = 0; i < table->transferCount; ++i) {
        TextureImage *image = ((TexSlot *)table)->images + i;
        unsigned *packet = state->packet;
        packet[0] = DMA_CNT | 6;
        packet[1] = 0;
        packet[3] = VIF_DIRECTHL | 6;
        packet[2] = VIF_FLUSH;
        state->packet = packet + 28;
        int qwc = buildTransferPacket(packet + 4, (PglImageFormat *)&image->base, 0, 0,
                                      image->width, image->height);
        REFERENCE_PIXELS(state, image->pixels, qwc);
    }
}

void pgluLoadTexturesDirect(TexTable *table) {
    unsigned long packet[12];
    flushTexturePath();
    for (int i = 0; i < table->transferCount; ++i) {
        TextureImage *image = ((TexSlot *)table)->images + i;
        int count = buildTransferPacket(packet, (PglImageFormat *)&image->base, 0, 0,
                                        image->width, image->height);
        FlushCache(0);
        pglAcquirePath(2);
        sendPathPacket(2, packet, 6);
        sendPathPacket(2, image->pixels, count);
        pglReleasePath(2);
    }
    pglWaitForPath(2);
}
}
