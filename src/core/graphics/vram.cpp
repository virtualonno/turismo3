#include "core/graphics/vram.h"
#include "core/graphics/pgl.h"
#include <eekernel.h>

inline void VramBlock::unlink()
{
    if (list) {
        if (prev)
            prev->next = next;
        else
            list->first = next;
        if (next)
            next->prev = prev;
        else
            list->last = prev;
        list = 0;
    }
}

inline void VramList::prepend(VramBlock *block)
{
    block->prev = 0;
    block->next = first;
    if (first)
        first->prev = block;
    else
        last = block;
    first = block;
    block->list = this;
}

inline void VramList::append(VramBlock *block)
{
    block->next = 0;
    block->prev = last;
    if (last)
        last->next = block;
    else
        first = block;
    last = block;
    block->list = this;
}

VramPool::VramPool()
{
}

VramPool::~VramPool()
{
}

void VramPool::initialize()
{
    for (int i = 1; i < 63; ++i)
        blocks[i].next = &blocks[i + 1];
    blocks[63].next = 0;
    blocks[0].list = &freeBlocks;
    unused = blocks + 1;
    blocks[0].next = 0;
    blocks[0].prev = 0;
    blocks[0].lower = 0;
    blocks[0].upper = 0;
    current = 0;
    freeBlocks.reset(blocks);
    active.reset(0);
    pending.reset(0);
    blocks[0].base = 0;
    blocks[0].size = 0x100000;
    largestFree = 0x100000;
    SemaParam param;
    param.maxCount = param.initCount = 1;
    semaphore = CreateSema(&param);
    locked = 0;
}

void VramPool::shutdown()
{
    DeleteSema(semaphore);
}

void VramPool::lock()
{
    WaitSema(semaphore);
    locked = 1;
    deferred = pglInFrame() != 0;
}

void VramPool::unlock()
{
    flush();
    locked = 0;
    SignalSema(semaphore);
}

int VramPool::allocate(int size, const void *key)
{
    if (!size)
        return -1;
    int wasLocked = locked;
    if (!wasLocked)
        lock();
    if (current) {
        retire(current);
        current = 0;
    }
    VramBlock *block = takeBlock(size);
    if (block) {
        block->key = key;
        active.prepend(block);
    }
    if (!wasLocked)
        unlock();
    if (block)
        return block->base;
    return -1;
}

void VramPool::release(int base)
{
    if (base < 0)
        return;
    int wasLocked = locked;
    if (!wasLocked)
        lock();
    for (VramBlock *b = active.last; b; b = b->prev) {
        if (b->base == base) {
            b->unlink();
            retire(b);
            break;
        }
    }
    if (!deferred)
        flush();
    if (!wasLocked)
        unlock();
}

int VramPool::reclaim(const void *key)
{
    int wasLocked = locked;
    if (!wasLocked)
        lock();
    VramBlock *block = takePending(key);
    if (block)
        active.prepend(block);
    if (!wasLocked)
        unlock();
    return block ? block->base : -1;
}

void VramPool::flush()
{
    if (!locked)
        return;
    if (current) {
        retire(current);
        current = 0;
    }
    /* Retain just the last synchronization command when draining the queue. */
    if (pending.first) {
        unsigned int *fence = 0;
        do {
            if (fence)
                *fence = 0;
            fence = pending.first->fence;
            freeOldest();
        } while (pending.first);
        if (deferred) {
            int mode = pglPath(PGL_IMAGE_PATH);
            pglFence(PGL_FENCE_WAIT);
            pglPath(mode);
        }
    }
}

VramBlock *VramPool::takeFree(int size)
{
    if (!unused)
        return 0;
    if (largestFree < size)
        return 0;
    /* Split on GS page boundaries. The free list contains only whole
       pages, so the largestFree check guarantees there will be a fit. */
    size = (size + 2047) & ~2047;
    VramBlock *fit = 0;
    /* Keep scanning after first fit to account for every remaining hole. */
    largestFree = 0;
    VramBlock *block;
    for (block = freeBlocks.first; block; block = block->next) {
        if (!fit && block->size - size >= 0) {
            fit = block;
            if (largestFree < block->size - size)
                largestFree = block->size - size;
        } else if (largestFree < block->size) {
            largestFree = block->size;
        }
    }
    if (fit->size == size) {
        fit->unlink();
        block = fit;
    } else {
        block = unused;
        unused = block->next;
        block->base = fit->base;
        block->size = size;
        block->lower = fit->lower;
        block->upper = fit;
        block->list = 0;
        fit->base += size;
        fit->size -= size;
        if (fit->lower)
            fit->lower->upper = block;
        fit->lower = block;
    }
    block->fence = 0;
    block->key = 0;
    block->uploaded = 0;
    return block;
}

VramBlock *VramPool::takeBlock(int size)
{
    VramBlock *block = takeFree(size);
    if (!block && pending.first) {
        unsigned int *fence = 0;
        do {
            if (fence)
                *fence = 0;
            fence = pending.first->fence;
            freeOldest();
            block = takeFree(size);
            if (block)
                break;
        } while (pending.first);
        if (deferred) {
            int mode = pglPath(PGL_IMAGE_PATH);
            pglFence(PGL_FENCE_WAIT);
            pglPath(mode);
        }
    }
    return block;
}

void VramPool::retire(VramBlock *block)
{
    if (deferred) {
        int mode = pglPath(PGL_LIST_PATH);
        block->fence = pglFence(PGL_FENCE_SIGNAL);
        pglPath(mode);
    } else {
        block->fence = 0;
    }
    pending.append(block);
}

void VramPool::freeOldest()
{
    /* Merge by physical adjacency, not by the order of the free list. */
    VramBlock *b = pending.first;
    b->unlink();
    VramBlock *lower = b->lower;
    if (lower && lower->list == &freeBlocks) {
        lower->upper = b->upper;
        lower->size += b->size;
        if (b->upper)
            b->upper->lower = lower;
        b->next = unused;
        unused = b;
        b = lower;
    }
    VramBlock *upper = b->upper;
    if (upper && upper->list == &freeBlocks) {
        upper->size += b->size;
        upper->lower = b->lower;
        upper->base = b->base;
        if (b->lower)
            b->lower->upper = upper;
        b->unlink();
        b->next = unused;
        unused = b;
        b = upper;
    }
    if (largestFree < b->size)
        largestFree = b->size;
    if (!b->list)
        freeBlocks.append(b);
}

VramBlock *VramPool::takePending(const void *key)
{
    if (!key)
        return 0;
    /* Reusing a pending upload cancels its old synchronization command. */
    for (VramBlock *b = pending.last; b; b = b->prev) {
        if (b->key == key) {
            if (b->fence)
                *b->fence = 0;
            b->unlink();
            return b;
        }
    }
    return 0;
}

VramBlock *VramPool::selectUpload(int size, const void *key)
{
    if (locked && deferred) {
        if (current) {
            if (key && current->key == key)
                return current;
            retire(current);
            current = 0;
        }
        VramBlock *block = takePending(key);
        if (block) {
            current = block;
            return block;
        }
        block = takeBlock(size);
        if (block) {
            block->key = key;
            current = block;
            block->uploaded = 0;
            return block;
        }
    }
    return 0;
}

int VramPool::uploadTexTable(TexTable *table)
{
    if (!table->blocks)
        return -1;
    VramBlock *block = selectUpload(table->blocks << 6, table);
    if (!block)
        return -1;
    if (!block->uploaded) {
        block->uploaded = 1;
        pgluRemapTextures(table, block->base);
        int mode = pglPath(PGL_IMAGE_PATH);
        pgluLoadTextures(table);
        pglFence(PGL_FENCE_SIGNAL);
        pglPath(PGL_LIST_PATH);
        pglFence(PGL_FENCE_WAIT);
        pglPath(mode);
        pglTexFlush();
    }
    return block->base;
}

int VramPool::uploadImage(int format, int width, int height, const void *pixels)
{
    int stride;
    int size = pglImageSize(format, width, height, &stride);
    if (!size)
        return -1;
    VramBlock *block = selectUpload(size, pixels);
    if (!block)
        return -1;
    if (!block->uploaded) {
        block->uploaded = 1;
        int mode = pglPath(PGL_IMAGE_PATH);
        pglWritePixels(block->base, format, stride, 0, 0, width, height, pixels);
        pglFence(PGL_FENCE_SIGNAL);
        pglPath(PGL_LIST_PATH);
        pglFence(PGL_FENCE_WAIT);
        pglPath(mode);
        pglTexFlush();
    }
    pglTexImage(0, block->base, format, stride);
    pglTexSize(width, height);
    return block->base;
}
