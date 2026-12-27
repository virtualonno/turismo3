#ifndef GT3_CORE_SYSTEM_PDISTD_ALLOCATOR_H
#define GT3_CORE_SYSTEM_PDISTD_ALLOCATOR_H

#include "gt3/edition.h"

namespace pdistd {

// Hands out aligned blocks from one region of memory. Each block starts with its
// header. One list joins every block in address order, a second the free ones.
class Allocator {
    struct Block {
        Block *prev, *next;
        // Both free links are -1 while the block is in use.
        Block *prevFree, *nextFree;

        unsigned int size() const {
            return reinterpret_cast<const unsigned char *>(next)
                 - reinterpret_cast<const unsigned char *>(this);
        }
    };
    Block *start, *end;
    Block *first, *freeList;
    unsigned int firstFit;

public:
    explicit Allocator(unsigned int firstFit = 0);
    Allocator(void *memory, unsigned int size, unsigned int firstFit);
    virtual ~Allocator();
    void reset() {
        start = 0;
        end = 0;
        first = 0;
        freeList = 0;
    }
    // The labelled members keep the symbol names that most callers still declare.
    void *init(void *memory, unsigned int size) __asm__("pdistdAllocatorInit__FUiUiUi");
    void *release() __asm__("pdistdAllocatorRelease");
    void *allocate(unsigned int size, unsigned int alignment) __asm__("pdistdAllocatorAllocate");
    void *reallocate(void *ptr, unsigned int size, unsigned int alignment);
    void free(void *ptr) __asm__("pdistdAllocatorFree");
    unsigned int largestFreeBlock() const;
    unsigned int totalFree() const;
    void debug() const __asm__("pdistdAllocatorDebug__FP12PdiDebugHeap");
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

} // namespace pdistd

#endif
