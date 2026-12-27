#ifndef GT3_CORE_SYSTEM_PDISTD_HEAP_H
#define GT3_CORE_SYSTEM_PDISTD_HEAP_H

#include "gt3/edition.h"
#include <stddef.h>

namespace pdistd {

size_t getHeapMaxFreeSize();
size_t getHeapTotalFreeSize();
void debugDumpHeap();
#if GT3_SDK_224
size_t getHeapBlockCount();
#endif

void *calloc(size_t count, size_t size);
void free(void *ptr);
void *malloc(size_t size);
void *realloc(void *ptr, size_t size);
void *memalign(size_t align, size_t size);

} // namespace pdistd

#endif
