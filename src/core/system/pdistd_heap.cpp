#include "core/menu/interrupt_lock.h"
#include "core/system/pdistd_allocator.h"
#include "core/system/pdistd_heap.h"

#include <string.h>

extern char _end[];

namespace pdistd {

static unsigned int s_heapStart = 0;
static unsigned int s_heapSize = 0;
static char *s_heapLo = _end;
static unsigned int s_heapHi = 0x01f00000u;

static Allocator s_allocator;

void initHeap() {
    int enabled = disableInterrupts();
    if (s_heapStart == 0) {
        int start = ((int)s_heapLo + 15) & -16;
        int size = ((int)s_heapHi - start) & -16;
        memset((void *)start, 0, size);
        s_allocator.init((void *)start, size);
        s_heapStart = start;
        s_heapSize = size;
    }
    if (enabled)
        EI();
}

size_t getHeapMaxFreeSize() {
    return s_allocator.largestFreeBlock();
}

size_t getHeapTotalFreeSize() {
    return s_allocator.totalFree();
}

void debugDumpHeap() {
    s_allocator.debug();
}

#if GT3_SDK_224
size_t getHeapBlockCount() {
    return s_allocator.blockCount();
}
#endif

void *calloc(size_t count, size_t size) {
    initHeap();
    return s_allocator.allocate(count * size, 16);
}

void free(void *ptr) {
    if (ptr != 0) {
        s_allocator.free(ptr);
    }
}

void *malloc(size_t size) {
    initHeap();
    return s_allocator.allocate(size, 16);
}

void *realloc(void *ptr, size_t size) {
    initHeap();
    return s_allocator.reallocate(ptr, size, 16);
}

void *memalign(size_t align, size_t size) {
    initHeap();
    return s_allocator.allocate(size, align);
}

} // namespace pdistd
