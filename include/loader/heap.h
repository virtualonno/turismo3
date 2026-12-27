#ifndef LOADER_HEAP_H
#define LOADER_HEAP_H

#include "gt3/edition.h"

#ifdef __cplusplus
extern "C" {
#endif
extern char _end[], _stack[];
#ifdef __cplusplus
}
#endif

namespace pdistd {

// Hands out aligned blocks from one region of memory. Each block starts with its
// header. One list joins every block in address order, a second the free ones.
class Allocator {
    struct Block {
        Block *prev, *next;
        // Both free links are -1 while the block is in use.
        Block *prevFree, *nextFree;

        unsigned int size() const { return (char *)next - (char *)this; }
    };
    Block *start, *end;
    Block *first, *freeList;
    unsigned int firstFit;

public:
    explicit Allocator(unsigned int firstFit);
    Allocator(void *memory, unsigned int size, unsigned int firstFit);
    virtual ~Allocator();
    void reset() {
        start = 0;
        end = 0;
        first = 0;
        freeList = 0;
    }
    void *init(void *memory, unsigned int size);
    void *release();
    void *allocate(unsigned int size, unsigned int alignment);
    void *reallocate(void *ptr, unsigned int size, unsigned int alignment);
    void free(void *ptr);
    unsigned int largestFreeBlock() const;
    unsigned int totalFree() const;
    void debug() const;
#if GT3_SDK_224
    int blockCount() const;
#endif

private:
    Block *align(Block *block, unsigned int alignment);
    void restoreFirst(Block *block);
    Block *split(Block *block, unsigned int offset);
    void merge(Block *block, Block *next);
    void linkFree(Block *block);
    void unlinkFree(Block *block);
    bool isInUse(Block *block) const {
        if (block < start)
            return false;
        if (block >= end)
            return false;
        if (block->prevFree != (Block *)-1)
            return false;
        return block->nextFree == (Block *)-1;
    }
};

void initHeap();
unsigned int largestFreeBlock();
unsigned int totalFree();
void debugHeap();
#if GT3_SDK_224
int blockCount();
#endif
void *allocateArray(unsigned int count, unsigned int size);
void free(void *ptr);
void *allocate(unsigned int size);
void *reallocate(void *ptr, unsigned int size);
void *allocateAligned(unsigned int alignment, unsigned int size);

}

#endif
