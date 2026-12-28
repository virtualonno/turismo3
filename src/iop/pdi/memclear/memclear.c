#include "iop/kernel.h"

ModuleInfo Module = { "MemoryClear", 0x0101 };

static void clear_free_memory(void)
{
    unsigned long size;
    void *ptr;

    size = QueryMaxFreeMemSize();
    if (size != 0) {
        ptr = AllocSysMemory(0, size, (void *)0);
        if (ptr != (void *)0) {
            memset(ptr, 0, size);
            clear_free_memory();
            FreeSysMemory(ptr);
        }
    }
}

int start(void)
{
    int oldstat;

    CpuSuspendIntr(&oldstat);
    clear_free_memory();
    CpuResumeIntr(oldstat);
    return NO_RESIDENT_END;
}
