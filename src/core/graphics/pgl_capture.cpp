#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl.h"
#include <eekernel.h>

#define SET_FLAG(flags, bits) do { (flags) |= (bits); } while (0)
#define CLEAR_FLAG(flags, bits) do { (flags) &= ~(bits); } while (0)

/* Moves a packet address into the segment the EE writes packets through. */
static inline unsigned int packetAddress(PglState *pgl, unsigned int address) {
    unsigned int result = 0;
    if (address)
        result = (address & 0x0fffffff) | pgl->addressMode;
    return result;
}

#define REMAP_ADDRESS(pgl, pointer) do { \
        *(unsigned int *)&(pointer) = packetAddress(pgl, (unsigned int)(pointer)); \
    } while (0)

/* Continues a chain at another packet. */
static inline void linkChain(void *chain, const void *next) {
    unsigned int *tag = (unsigned int *)chain;
    tag[0] = DMA_NEXT;
    tag[1] = (unsigned int)next & 0x0fffffff;
    tag[2] = 0;
    tag[3] = 0;
}

/* Calls one chain of a captured list. */
static inline void callChain(PglState *pgl, const void *chain, unsigned int command) {
    unsigned int *tag = pgl->packet;
    tag[0] = DMA_CALL;
    tag[1] = (unsigned int)chain & 0x0fffffff;
    tag[2] = command;
    tag[3] = 0;
    pgl->packet = tag + 4;
}

extern "C" void pglEnable(int mode) {
    PglState *pgl = pglContext();
    switch (mode) {
    case 0:
        break;
    case PGL_PATH3:
        if (pgl->inFrame || pgl->inList)
            pglMaskPath3(0);
        pgl->lockPath = 0;
        break;
    case PGL_ALPHA_TEST:
        pgl->test.ATE = 1;
        pgl->dirty |= DIRTY_TEST;
        break;
    case PGL_DESTINATION_ALPHA_TEST:
        pgl->test.DATE = 1;
        pgl->dirty |= DIRTY_TEST;
        break;
    case PGL_DEPTH_TEST:
        pgl->depthEnabled = 1;
        pgl->test.ZTST = pgl->depthFunc;
        pgl->zbuf.ZMSK = pgl->depthMask;
        pgl->test.ZTE = 1;
        pgl->dirty |= DIRTY_TEST | DIRTY_ZBUF;
        break;
    case PGL_BLEND:
        SET_FLAG(pgl->primitive, GS_PRIM_ABE);
        break;
    case PGL_FOG:
        SET_FLAG(pgl->primitive, GS_PRIM_FGE);
        break;
    case PGL_ANTIALIAS:
        SET_FLAG(pgl->primitive, GS_PRIM_AA1);
        break;
    case PGL_TEXTURE:
        SET_FLAG(pgl->primitive, GS_PRIM_TME);
        break;
    case PGL_DITHER:
        pgl->dthe.DTHE = 1;
        pgl->dirty |= DIRTY_DTHE;
        break;
    case PGL_TEXTURE_GEN:
        pgl->texCoordGeneration = 1;
        break;
    case PGL_COLOR_GEN:
        pgl->colorGeneration = 1;
        break;
    case PGL_COLOR_CLAMP:
        pgl->colclamp.CLAMP = 1;
        pgl->dirty |= DIRTY_COLCLAMP;
        break;
    case PGL_COLOR_MATERIAL:
        pgl->colorMaterial = 1;
        break;
    case PGL_LIGHTING:
        SET_FLAG(pgl->lightDirty, LIGHT_ENABLED);
        break;
    case PGL_LIGHT0:
    case PGL_LIGHT0 + 1:
    case PGL_LIGHT0 + 2:
    case PGL_LIGHT0 + 3:
    case PGL_LIGHT0 + 4:
    case PGL_LIGHT0 + 5:
    case PGL_LIGHT0 + 6:
    case PGL_LIGHT0 + 7:
        pgl->lights[mode - PGL_LIGHT0].enabled = 1;
        pgl->lightDirty |= LIGHT_LIST;
        break;
    case 14:
        pgl->unusedCapA = 1;
        break;
    case PGL_CULL_FACE:
        pgl->fogEnabled = 1;
        pglUpdateFog(pgl);
        break;
    case PGL_CLIP:
        pgl->fogExtended = 1;
        pglUpdateFog(pgl);
        break;
    case 16:
        pgl->unusedCapB = 1;
        break;
    case PGL_TEXTURE_MATRIX:
        pgl->textureMatrix = 1;
        break;
    case PGL_NORMAL_SCALE:
        pgl->normalScale = 1;
        pgl->matrixDirty = 1;
        break;
    case PGL_TEXTURE_TRANSFORM:
        pgl->textureTransformEnabled = 1;
        break;
    }
}

extern "C" void pglDisable(int mode) {
    PglState *pgl = pglContext();
    switch (mode) {
    case 0:
        break;
    case PGL_PATH3:
        if (pgl->inFrame || pgl->inList)
            pglMaskPath3(1);
        pgl->lockPath = 1;
        break;
    case PGL_ALPHA_TEST:
        pgl->test.ATE = 0;
        pgl->dirty |= DIRTY_TEST;
        break;
    case PGL_DESTINATION_ALPHA_TEST:
        pgl->test.DATE = 0;
        pgl->dirty |= DIRTY_TEST;
        break;
    case PGL_DEPTH_TEST:
        /* The GS has no working ZTE = 0; an always-passing test stands in. */
        pgl->depthEnabled = 0;
        pgl->test.ZTST = GS_ZTST_ALWAYS;
        pgl->zbuf.ZMSK = 1;
        pgl->test.ZTE = 1;
        pgl->dirty |= DIRTY_TEST | DIRTY_ZBUF;
        break;
    case PGL_BLEND:
        CLEAR_FLAG(pgl->primitive, GS_PRIM_ABE);
        break;
    case PGL_FOG:
        CLEAR_FLAG(pgl->primitive, GS_PRIM_FGE);
        break;
    case PGL_ANTIALIAS:
        CLEAR_FLAG(pgl->primitive, GS_PRIM_AA1);
        break;
    case PGL_TEXTURE:
        CLEAR_FLAG(pgl->primitive, GS_PRIM_TME);
        break;
    case PGL_DITHER:
        pgl->dthe.DTHE = 0;
        pgl->dirty |= DIRTY_DTHE;
        break;
    case PGL_TEXTURE_GEN:
        pgl->texCoordGeneration = 0;
        break;
    case PGL_COLOR_GEN:
        pgl->colorGeneration = 0;
        break;
    case PGL_COLOR_CLAMP:
        pgl->colclamp.CLAMP = 0;
        pgl->dirty |= DIRTY_COLCLAMP;
        break;
    case PGL_COLOR_MATERIAL:
        pgl->colorMaterial = 0;
        break;
    case PGL_LIGHTING:
        CLEAR_FLAG(pgl->lightDirty, LIGHT_ENABLED);
        break;
    case PGL_LIGHT0:
    case PGL_LIGHT0 + 1:
    case PGL_LIGHT0 + 2:
    case PGL_LIGHT0 + 3:
    case PGL_LIGHT0 + 4:
    case PGL_LIGHT0 + 5:
    case PGL_LIGHT0 + 6:
    case PGL_LIGHT0 + 7:
        pgl->lights[mode - PGL_LIGHT0].enabled = 0;
        pgl->lightDirty |= LIGHT_LIST;
        break;
    case 14:
        pgl->unusedCapA = 0;
        break;
    case PGL_CULL_FACE:
        pgl->fogEnabled = 0;
        pglUpdateFog(pgl);
        break;
    case PGL_CLIP:
        pgl->fogExtended = 0;
        pglUpdateFog(pgl);
        break;
    case 16:
        pgl->unusedCapB = 0;
        break;
    case PGL_TEXTURE_MATRIX:
        pgl->textureMatrix = 0;
        break;
    case PGL_NORMAL_SCALE:
        pgl->normalScale = 0;
        pgl->matrixDirty = 1;
        break;
    case PGL_TEXTURE_TRANSFORM:
        pgl->textureTransformEnabled = 0;
        break;
    }
}

extern "C" void pglMaskPath3(unsigned char mask) {
    pglPath(PGL_LIST_PATH);
    PglState *pgl = pglContext();
    __pglFlushVertices();
    unsigned int *packet = pgl->packet;
    pgl->packet = packet + 4;
    packet[0] = DMA_CNT;
    packet[1] = 0;
    packet[2] = VIF_FLUSH;
    packet[3] = VIF_MSKPATH3 | (mask << 15);
}

extern "C" void pglSetDrawMode(int mode) {
    PglState *pgl = pglContext();
    pgl->drawMode = mode;
    pglUpdateFog(pgl);
}

extern "C" void pglSetReadMode(int mode) {
    PglState *pgl = pglContext();
    pgl->readMode = mode;
    pglUpdateFog(pgl);
}

extern "C" void pglSetPacketBuffer(void *buffer, int size) {
    PglState *pgl = pglContext();
    pgl->bufferBase = buffer;
    pgl->bufferSize = size;
    pgl->packet = (unsigned int *)packetAddress(pgl, (unsigned int)buffer);
    pgl->limit = packetAddress(pgl, (unsigned int)buffer + size);
    if (pgl->uncached) {
        EE_SYNC_L();
        FlushCache(0);
    }
}

extern "C" unsigned int pglPacketPosition() {
    PglState *pgl = pglContext();
    return (unsigned int)pgl->packet;
}

extern "C" unsigned int pglPacketAvailable() {
    PglState *pgl = pglContext();
    return pgl->limit - (unsigned int)pgl->packet;
}

extern "C" void pglUncachedPackets(unsigned int mode) {
    PglState *pgl = pglContext();
    if (pgl->uncached == mode)
        return;
    switch (mode) {
    case PGL_CACHED: pgl->addressMode = 0; break;
    case PGL_UNCACHED: pgl->addressMode = 0x20000000; break;
    case PGL_UNCACHED_ACCELERATED: pgl->addressMode = 0x30000000; break;
    default: return;
    }
    if (pgl->inFrame) {
        REMAP_ADDRESS(pgl, pgl->packet);
        REMAP_ADDRESS(pgl, pgl->limit);
        REMAP_ADDRESS(pgl, pgl->head[0]);
        REMAP_ADDRESS(pgl, pgl->head[1]);
        if (!pgl->uncached) {
            EE_SYNC_L();
            FlushCache(0);
        }
        pgl->uncached = mode;
    }
}

/* Path 3 starts with an empty chain; path 1 starts by restoring the VIF1 state
   that geometry packets rely on. */
extern "C" PglPacket *pglBeginFrame() {
    PglState *pgl = pglContext();
    if (pgl->inFrame)
        return 0;
    unsigned int *next = pgl->packet;
    pgl->currentPacket = (PglPacket *)next;
    next += 4;
    pgl->currentPacket->chain[1] = next;
    pgl->head[1] = next;
    next += 4;
    next[0] = DMA_CNT | 1;
    next[1] = 0;
    next[2] = VIF_BASE;
    next[3] = VIF_OFFSET | 435;
    next[4] = VIF_STCYCL | 0x404;
    next[5] = VIF_STMOD;
    next[6] = VIF_STMASK;
    next[7] = STMASK_VERTEX;
    pgl->currentPacket->chain[0] = next;
    pgl->packet = next + 8;
    pgl->dirty = PGL_ALL_REGISTERS;
    pgl->head[0] = 0;
    pgl->activePath = 0;
    pgl->savedEnabled[0] = PGL_GEOMETRY_REGISTERS;
    pgl->enabled = PGL_GEOMETRY_REGISTERS;
    pgl->savedEnabled[1] = 0;
    pgl->stripTag = STMASK_VERTEX;
    pgl->matrixDirty = 1;
    pgl->inFrame = 1;
    pgl->depthValid = 0;
    pgl->halfHeight = 0;
    pgl->interlaced = 0;
    pgl->vertexCount = 0;
    pgl->triangleCount = 0;
    pgl->stripCount = 0;
    return pgl->currentPacket;
}

extern "C" void pglEndFrame() {
    PglState *pgl = pglContext();
    if (pgl->inList)
        endGraphCapture();
    if (!pgl->inFrame)
        return;
    unsigned int *geometry, *image, *next;
    if (!pgl->activePath) {
        geometry = pgl->packet;
        image = (unsigned int *)pgl->head[1];
        next = geometry;
    } else {
        image = pgl->packet;
        geometry = (unsigned int *)pgl->head[0];
        next = image;
    }
    geometry[0] = DMA_END;
    geometry[1] = 0;
    geometry[2] = 0;
    geometry[3] = 0;
    image[0] = DMA_END;
    image[1] = 0;
    image[2] = 0;
    image[3] = 0;
    pgl->packet = next + 4;
    pgl->inFrame = 0;
    if (!pgl->uncached) {
        EE_SYNC_L();
        FlushCache(0);
    }
}

extern "C" PglList *beginGraphCapture() {
    PglState *pgl = pglContext();
    if (pgl->inList)
        endGraphCapture();
    __pglFlushVertices();
    unsigned int *next = pgl->packet;
    if (pgl->inFrame) {
        if (!pgl->activePath)
            pgl->head[0] = next;
        else
            pgl->head[1] = next;
        next += 4;
        pgl->currentPacket->resume[0] = pgl->head[0];
        pgl->currentPacket->resume[1] = pgl->head[1];
    }
    pgl->currentList = (PglList *)next;
    next += 4;
    pgl->currentList->chain[1] = next;
    pgl->head[1] = next;
    next += 4;
    pgl->enabled = pgl->savedEnabled[0];
    /* Stored as an address word, it stays ahead of the tag it points to. */
    *(unsigned int *)&pgl->currentList->chain[0] = (unsigned int)next;
    next[0] = DMA_CNT;
    next[1] = 0;
    next[2] = VIF_STMASK;
    next[3] = STMASK_VERTEX;
    next += 4;
    pgl->stripTag = STMASK_VERTEX;
    pgl->packet = next;
    pgl->head[0] = 0;
    if (pgl->activePath == 1) {
        pgl->activePath = 0;
        pglPath(PGL_IMAGE_PATH);
    }
    pgl->inList = 1;
    pgl->depthValid = 0;
    pgl->changed = 0;
    return pgl->currentList;
}

/* Ends both chains with a return, then links the interrupted frame past the list. */
extern "C" void endGraphCapture() {
    PglState *pgl = pglContext();
    if (!pgl->inList)
        return;
    pgl->dirty = pgl->changed;
    pgl->currentList->registers = pgl->changed;
    unsigned int *geometry, *image;
    unsigned int *next = pgl->packet;
    if (!pgl->activePath) {
        geometry = next;
        image = (unsigned int *)pgl->head[1];
    } else {
        geometry = (unsigned int *)pgl->head[0];
        image = next;
    }
    geometry[0] = DMA_RET;
    geometry[1] = 0;
    geometry[2] = 0;
    geometry[3] = 0;
    image[0] = DMA_RET;
    image[1] = 0;
    image[2] = 0;
    image[3] = 0;
    next += 4;
    pgl->packet = next;
    pgl->inList = 0;
    if (pgl->inFrame) {
        PglPacket *packet = pgl->currentPacket;
        pgl->head[0] = (void *)packetAddress(pgl, (unsigned int)packet->resume[0]);
        pgl->head[1] = (void *)packetAddress(pgl, (unsigned int)packet->resume[1]);
        unsigned int *tag = (unsigned int *)(!pgl->activePath ? pgl->head[0] : pgl->head[1]);
        tag[0] = DMA_NEXT;
        tag[1] = (unsigned int)next & 0x0fffffff;
        tag[2] = 0;
        tag[3] = 0;
    }
}

extern "C" void replayGraphCapture(PglList *list) {
    PglState *pgl = pglContext();
    if (!pgl->inFrame)
        return;
    int previous = pgl->activePath;
    pglPath(PGL_IMAGE_PATH);
    callChain(pgl, list->chain[1], 0);
    pglPath(PGL_LIST_PATH);
    __pglFlushVertices();
    callChain(pgl, list->chain[0], VIF_FLUSH);
    pgl->dirty = list->registers;
    pglPath(previous);
}

/* Selects the path that receives commands and returns the previous one. */
extern "C" int pglPath(int index) {
    PglState *pgl = pglContext();
    int previous = pgl->activePath;
    if (index == previous)
        return previous;
    if (pgl->lockPath && index == 1)
        return previous;
    if (!pgl->inFrame && !pgl->inList) {
        pgl->activePath = index;
        return previous;
    }
    unsigned int *next = pgl->packet;
    if (!pgl->activePath) {
        pgl->head[0] = next;
        next += 4;
        pgl->savedEnabled[0] = pgl->enabled;
        pgl->enabled = pgl->savedEnabled[1];
        linkChain(pgl->head[1], next);
    } else {
        pgl->head[1] = next;
        next += 4;
        pgl->savedEnabled[1] = pgl->enabled;
        pgl->enabled = pgl->savedEnabled[0];
        linkChain(pgl->head[0], next);
    }
    pgl->packet = next;
    pgl->activePath = index;
    return previous;
}

/* Appends a tag that interrupts when the active path reaches it, and returns
   the word holding the interrupt bit. */
extern "C" unsigned int *pglFence(int mask) {
    PglState *pgl = pglContext();
    if (!pgl->inFrame && !pgl->inList)
        return 0;
    unsigned int *tag = pgl->packet;
    if (!pgl->activePath) {
        pgl->packet = tag + 4;
        tag[0] = DMA_CNT;
        tag[1] = 0;
        tag[2] = 0;
        tag[3] = mask | (VIF_IRQ | VIF_FLUSH);
        tag += 3;
    } else {
        if (mask & 0x20000) {
            tag[0] = DMA_CNT | 1;
            tag[1] = 0;
            tag[2] = 0;
            tag[3] = 0;
            SET_REGISTER(tag + 4, 0x1000000000008000L, GS_REG_AD);
            tag += 8;
        }
        pgl->packet = tag + 4;
        tag[0] = mask | (DMA_IRQ | DMA_CNT);
        tag[1] = 0;
        tag[2] = 0;
        tag[3] = 0;
    }
    return tag;
}
