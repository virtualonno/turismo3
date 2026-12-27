#include "core/menu/interrupt_lock.h"
#include "core/system/pdistd_allocator.h"
#include "core/system/pdistd_print_format.h"
#include <string.h>

static inline unsigned int alignUp(unsigned int value, unsigned int alignment) {
    unsigned int mask = alignment - 1;
    return (value + mask) & ~mask;
}

namespace pdistd {

Allocator::Allocator(unsigned int firstFit) : firstFit(firstFit) {
    reset();
}

Allocator::Allocator(void *memory, unsigned int size, unsigned int firstFit)
    : firstFit(firstFit) {
    init(memory, size);
}

Allocator::~Allocator() {
    reset();
}

// Move a free block's header up until its data is aligned. A gap wide enough to
// be a block itself stays free.
Allocator::Block *Allocator::align(Block *block, unsigned int alignment) {
    unsigned int data = (unsigned int)(block + 1);
    unsigned int aligned = alignUp(data, alignment);
    if (data == aligned)
        return block;
    unsigned int gap = aligned - data;
    Block *result;
    if (gap < 2 * sizeof(Block)) {
        result = (Block *)aligned - 1;
        Block *prev = block->prev;
        Block *next = block->next;
        result->prev = prev;
        result->next = next;
        if (prev)
            prev->next = result;
        else
            first = result;
        if (next < end)
            next->prev = result;
    } else {
        result = split(block, gap);
        linkFree(block);
    }
    return result;
}

// Undo what align() did to the region's first block: its header starts the region again.
void Allocator::restoreFirst(Block *block) {
    Block *head = start;
    Block *next = block->next;
    first = head;
    head->prev = 0;
    head->next = next;
    if (next < end)
        next->prev = head;
}

Allocator::Block *Allocator::split(Block *block, unsigned int offset) {
    Block *next = block->next;
    Block *rest = reinterpret_cast<Block *>(reinterpret_cast<unsigned char *>(block) + offset);
    if (next < end)
        next->prev = rest;
    rest->next = next;
    block->next = rest;
    rest->prev = block;
    return rest;
}

void Allocator::merge(Block *block, Block *next) {
    block->next = next->next;
    if (block->next < end)
        block->next->prev = block;
}

void Allocator::linkFree(Block *block) {
    Block *head = freeList;
    block->prevFree = 0;
    block->nextFree = head;
    if (head)
        head->prevFree = block;
    freeList = block;
}

void Allocator::unlinkFree(Block *block) {
    Block *prev = block->prevFree;
    Block *next = block->nextFree;
    if (prev)
        prev->nextFree = next;
    else
        freeList = next;
    if (next)
        next->prevFree = prev;
}

// Manage a new region as one free block. Returns the start of the previous region.
void *Allocator::init(void *memory, unsigned int size) {
    Block *previous = start;
    int base = ((int)memory + 15) & ~15;
    size -= base - (int)memory;
    size &= ~15;
    start = (Block *)base;
    end = (Block *)(base + size);
    first = start;
    freeList = start;
    start->prev = 0;
    start->next = end;
    start->prevFree = 0;
    start->nextFree = 0;
    return previous;
}

// Give up the region and return its start.
void *Allocator::release() {
    Block *previous = start;
    reset();
    return previous;
}

// Take the smallest free block that fits, or the first one that does if firstFit is set.
void *Allocator::allocate(unsigned int size, unsigned int alignment) {
    if (alignment < sizeof(Block))
        alignment = sizeof(Block);
    unsigned int need = alignUp(size, alignment) + sizeof(Block);
    int enabled = disableInterrupts();

    unsigned int takeFirst = firstFit;
    Block *best = 0;
    unsigned int bestSize = 0;
    for (Block *block = freeList; block; block = block->nextFree) {
        unsigned int data = (unsigned int)(block + 1);
        unsigned int gap = alignUp(data, alignment) - data;
        unsigned int blockSize = block->size();
        if (blockSize < need + gap)
            continue;
        if (!best || blockSize <= bestSize) {
            best = block;
            bestSize = blockSize;
            if (takeFirst)
                break;
        }
    }

    if (best) {
        unlinkFree(best);
        best = align(best, alignment);
        bestSize = best->size();
        if (bestSize >= need + 2 * sizeof(Block))
            linkFree(split(best, need));
        best->nextFree = best->prevFree = (Block *)-1;
    }

    if (enabled)
        EI();
    return best ? best + 1 : 0;
}

void *Allocator::reallocate(void *ptr, unsigned int size, unsigned int alignment) {
    if (!ptr)
        return allocate(size, alignment);
    Block *block = (Block *)ptr - 1;
    if (!isInUse(block))
        return 0;

    int enabled = disableInterrupts();
    void *result = ptr;
    unsigned int need = alignUp(size, sizeof(Block)) + sizeof(Block);
    if (block->size() < need) {
        result = 0;
        Block *next = block->next;
        if (next < end && next->prevFree != (Block *)-1) {
            unlinkFree(next);
            merge(block, next);
            if (block->size() >= need + 2 * sizeof(Block)) {
                linkFree(split(block, need));
                result = ptr;
            }
        }
    }
    if (enabled)
        EI();
    if (!result) {
        result = allocate(need, alignment);
        memcpy(result, ptr, block->size());
        free(ptr);
    }
    return result;
}

void Allocator::free(void *ptr) {
    Block *block = (Block *)ptr - 1;
    if (!isInUse(block))
        return;
    int enabled = disableInterrupts();
    Block *prev = block->prev;
    if (prev) {
        if (prev->prevFree != (Block *)-1) {
            unlinkFree(prev);
            merge(prev, block);
            block = prev;
        }
    } else {
        restoreFirst(block);
    }
    Block *next = block->next;
    if (next < end && next->prevFree != (Block *)-1) {
        unlinkFree(next);
        merge(block, next);
    }
    linkFree(block);
    if (enabled)
        EI();
}

unsigned int Allocator::largestFreeBlock() const {
    int enabled = disableInterrupts();
    unsigned int largest = 0;
    for (Block *block = freeList; block; block = block->nextFree) {
        unsigned int size = block->size();
        if (largest < size)
            largest = size;
    }
    if (enabled)
        EI();
    return largest - sizeof(Block);
}

unsigned int Allocator::totalFree() const {
    int enabled = disableInterrupts();
    unsigned int total = 0;
    for (Block *block = freeList; block; block = block->nextFree)
        total += block->size() - sizeof(Block);
    if (enabled)
        EI();
    return total;
}

void Allocator::debug() const {
    int enabled = disableInterrupts();
    printf("Allocator::debug - %#010x %#010x\n", first, freeList);
    printf("  %#010x: --- start\n", start);
    for (Block *block = first; block >= start && block < end; block = block->next) {
        printf("  %#010x: %#010x %#010x %#010x %#010x %#010x\n",
               block, block->prev, block->next, block->prevFree, block->nextFree, block->size());
    }
    printf("  %#010x: --- end\n", end);
    if (enabled)
        EI();
}

#if GT3_SDK_224
// Counts only the free blocks.
int Allocator::blockCount() const {
    int enabled = disableInterrupts();
    int count = 0;
    for (Block *block = first; block >= start && block < end; block = block->next) {
        if (block->prevFree != (Block *)-1 && block->nextFree != (Block *)-1)
            ++count;
    }
    if (enabled)
        EI();
    return count;
}
#endif

}
