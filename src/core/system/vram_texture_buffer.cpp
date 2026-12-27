#include "core/graphics/pgl.h"
#include "core/graphics/vram.h"
#include "core/graphics/vram_texture_buffer.h"
#include "core/system/pdistd_heap.h"
#include <string.h>

VramTextureBuffer::VramTextureBuffer() {
    vramAddr = -1;
    vramSize = 0;
    sysBuf = 0;
    ownsSysBuf = 0;
}

VramTextureBuffer::~VramTextureBuffer() {
    release();
}

int VramTextureBuffer::allocate(int size) {
    release();
    vramAddr = gVramPool.allocate(size, 0);
    vramSize = size;
    return vramAddr;
}

void VramTextureBuffer::release() {
    gVramPool.release(vramAddr);
    if (ownsSysBuf) pdistd::free(sysBuf);
    vramAddr = -1;
    vramSize = 0;
    sysBuf = 0;
    ownsSysBuf = 0;
}

static inline void finishTransfer(int mode) {
    pglFence(0x20000);
    pglPath(0);
    pglFence(0x10000);
    pglPath(mode);
    pglTexFlush();
}

void VramTextureBuffer::upload(TexTable *table) {
    release();
    allocate(table->blocks << 6);
    pgluRemapTextures(table, vramAddr);
    if (pglInFrame()) {
        int mode = pglPath(1);
        pgluLoadTextures(table);
        finishTransfer(mode);
    } else {
        pgluLoadTexturesDirect(table);
    }
    sysBuf = table->entries;
    textureCount = table->entryCount;
    ownsSysBuf = 0;
}

void VramTextureBuffer::upload(int format, int width, int height, const void *pixels) {
    int stride;
    int size = pglImageSize(format, width, height, &stride);
    release();
    allocate(size);
    if (pglInFrame()) {
        int mode = pglPath(1);
        pglWritePixels(vramAddr, format, stride, 0, 0, width, height, pixels);
        finishTransfer(mode);
    } else {
        pglWritePixelsDirect(vramAddr, format, stride, 0, 0, width, height, pixels);
    }
    textureCount = 1;
    sysBuf = &single;
    pglTextureInit(sysBuf);
    pglTextureImage(sysBuf, 0, vramAddr, format, stride);
    pglTextureSize(sysBuf, width, height);
    pglTextureRegion(sysBuf, 0, 0, width - PglTexture::clampAdjustment);
    pglTextureRegion(sysBuf, 1, 0, height - PglTexture::clampAdjustment);
    pglTextureParameter(sysBuf, 4, 1);
    pglTextureParameter(sysBuf, 5, 1);
}

void VramTextureBuffer::copyTextures() {
    if (!ownsSysBuf) {
        int size = textureCount * sizeof(PglTexture);
        PglTexture *copy = (PglTexture *)pdistd::malloc(size);
        memcpy(copy, sysBuf, size);
        sysBuf = copy;
        ownsSysBuf = 1;
    }
}
