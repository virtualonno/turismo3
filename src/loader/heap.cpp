#include "loader/heap.h"
#include "loader/interrupt.h"
#include <string.h>

namespace pdistd {

static unsigned int heapActiveBase = 0;
static unsigned int heapActiveSize = 0;

static Allocator heap(0);

// The loader owns the space between the linked BSS and the EE stack.
unsigned int heapBase = (unsigned int)_end;
unsigned int heapLimit = (unsigned int)_stack;

void initHeap() {
    int enabled = disableLoaderInterrupts();
    if (!heapActiveBase) {
        int start = ((int)heapBase + 15) & -16;
        int size = ((int)heapLimit - start) & -16;
        memset((void *)start, 0, size);
        heap.init((void *)start, size);
        heapActiveBase = start;
        heapActiveSize = size;
    }
    restoreInterrupts(enabled);
}

unsigned int largestFreeBlock() {
    return heap.largestFreeBlock();
}

unsigned int totalFree() {
    return heap.totalFree();
}

void debugHeap() {
    heap.debug();
}

#if GT3_SDK_224
int blockCount() {
    return heap.blockCount();
}
#endif

void *allocateArray(unsigned int count, unsigned int size) {
    initHeap();
    return heap.allocate(count * size, 16);
}

void free(void *ptr) {
    if (ptr)
        heap.free(ptr);
}

void *allocate(unsigned int size) {
    initHeap();
    return heap.allocate(size, 16);
}

void *reallocate(void *ptr, unsigned int size) {
    initHeap();
    return heap.reallocate(ptr, size, 16);
}

void *allocateAligned(unsigned int alignment, unsigned int size) {
    initHeap();
    return heap.allocate(size, alignment);
}

}
