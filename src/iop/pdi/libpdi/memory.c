#include "iop/libpdi.h"

static void *allocSysMem(int type, int size) {
    void *ptr;
    int oldstat;

    for (;;) {
        CpuSuspendIntr(&oldstat);
        ptr = AllocSysMemory(type, size, NULL);
        CpuResumeIntr(oldstat);
        if (ptr != NULL) {
            return ptr;
        }
        DelayThread(1000);
    }
}

void *pdiAllocMemory(int size) {
    return allocSysMem(ALLOC_FIRST, size);
}

void *pdiAllocMemoryLast(int size) {
    return allocSysMem(ALLOC_LAST, size);
}

int pdiFreeMemory(void *ptr) {
    int oldstat;
    int ret;

    CpuSuspendIntr(&oldstat);
    ret = FreeSysMemory(ptr);
    CpuResumeIntr(oldstat);
    return ret;
}

u_long pdiQueryMaxFreeMemSize(void) {
    int oldstat;
    u_long ret;

    CpuSuspendIntr(&oldstat);
    ret = QueryMaxFreeMemSize();
    CpuResumeIntr(oldstat);
    return ret;
}

u_long pdiQueryTotalFreeMemSize(void) {
    int oldstat;
    u_long ret;

    CpuSuspendIntr(&oldstat);
    ret = QueryTotalFreeMemSize();
    CpuResumeIntr(oldstat);
    return ret;
}

void pdiSetMemoryDebug(int enabled) {
}

void *pdiAllocMemoryRange(unsigned int minSize, unsigned int alignUnit,
                          unsigned int maxSize, unsigned int *outSize) {
    unsigned int size;
    void *ptr;
    int oldstat;

    for (;;) {
        CpuSuspendIntr(&oldstat);
        size = QueryMaxFreeMemSize();
        if (size >= maxSize) {
            size = maxSize;
        } else {
            size -= size % alignUnit;
            if (size < minSize) {
                size = 0;
            }
        }
        ptr = NULL;
        if (size != 0) {
            ptr = AllocSysMemory(ALLOC_FIRST, size, NULL);
        }
        CpuResumeIntr(oldstat);
        if (ptr != NULL) {
            break;
        }
        DelayThread(1000);
    }
    *outSize = size;
    return ptr;
}
