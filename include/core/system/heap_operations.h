#ifndef GT3_CORE_SYSTEM_HEAP_OPERATIONS_H
#define GT3_CORE_SYSTEM_HEAP_OPERATIONS_H

struct PdiDebugHeap;
extern "C" void *pdistdAllocatorAllocate(void *heap, unsigned int size, unsigned int alignment);
extern "C" void pdistdAllocatorFree(void *heap, void *memory);
extern "C" int pdistdAllocatorRelease(int *state);
unsigned int pdistdAllocatorInit(unsigned int heap, unsigned int memory, unsigned int size);
void pdistdAllocatorDebug(PdiDebugHeap *heap);

#endif
