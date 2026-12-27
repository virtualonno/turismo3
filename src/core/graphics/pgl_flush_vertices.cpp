#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_packet.h"

extern "C" {
void pglDrawStripBody(float *vertices, void *normals, void *colors, void *texCoords, int count);
/* Strips reach VU1, so path 3 cannot carry them. */
void submitHudStrip(float *vertices, void *normals, void *colors, void *texCoords, int count) {
    PglState *pgl = pglContext();
    if (count < 3)
        return;
    if (!pgl->activePath) ({ pglDrawStripBody(vertices, normals, colors, texCoords, count); });
}

void pglInvalidateRegisters() {
    PglState *pgl = pglContext();
    pgl->dirty = PGL_ALL_REGISTERS;
    __pglFlushVertices();
}

/* Sends the enabled registers whose shadows changed. */
void __pglFlushVertices() {
    PglState *pgl = pglContext();
    if (!pgl->inFrame && !pgl->inList) {
        pgl->dirty = 0;
        return;
    }
    unsigned int *base = pgl->packet;
    int qwc = pglFlushDirtyRegisters(pgl, (PglRegisterWrite *)(base + 8));
    if (qwc) {
        int total = qwc + 1;
        base[0] = DMA_CNT | total;
        base[1] = 0;
        base[2] = VIF_FLUSH;
        base[3] = VIF_DIRECT | total;
        SET_REGISTER(base + 4, (unsigned int)(qwc | 0x8000) | (0x8000L << 45), GS_REG_AD);
        pgl->packet = (unsigned int *)((PglRegisterWrite *)base + (qwc + 2));
    }
}
}
