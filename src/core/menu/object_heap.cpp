#include "core/system/pdistd_allocator.h"

// The menu owns a stack of four heaps; -1 denotes an empty stack.
static pdistd::Allocator menuHeaps[4];
int currentMenuHeap = -1;

pdistd::Allocator *currentMenuHeapAddress() {
    return &menuHeaps[currentMenuHeap];
}

void allocShortmenuHeap(void *memory, int size) {
    currentMenuHeap++;
    menuHeaps[currentMenuHeap].reset();
    menuHeaps[currentMenuHeap].init(memory, size);
}

void freeShortmenuHeap() {
    menuHeaps[currentMenuHeap].release();
    menuHeaps[currentMenuHeap--].reset();
}

int menuHeapIndex() {
    return currentMenuHeap;
}

bool hasMenuHeap() {
    return menuHeapIndex() >= 0;
}
