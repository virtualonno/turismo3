/* PlayStation 2 EE kernel library (libkernl:cache). */
#include <eekernel.h>

static __inline__ u_int suspend_interrupts(void)
{
    u_int status;

    __asm__ __volatile__("mfc0 %0, $12" : "=r"(status));
    status &= 0x10000;
    if (status) {
        DI();
    }
    return status;
}

void _sceSDC(u_int start, u_int end)
{
    int index;
    u_int tag, address;

    for (index = 0; index < 4096; index += 64) {
        __asm__ __volatile__("sync.l\n\tcache 0x10, 0(%1)\n\tsync.l\n\tmfc0 %0, $28"
                             : "=r"(tag) : "r"(index) : "memory");
        address = (tag & 0xfffff000) + index;
        if (address >= start && address <= end)
            __asm__ __volatile__("sync.l\n\tcache 0x14, 0(%0)\n\tsync.l"
                                 : : "r"(index) : "memory");

        __asm__ __volatile__("sync.l\n\tcache 0x10, 1(%1)\n\tsync.l\n\tmfc0 %0, $28"
                             : "=r"(tag) : "r"(index) : "memory");
        address = (tag & 0xfffff000) + index;
        if (address >= start && address <= end)
            __asm__ __volatile__("sync.l\n\tcache 0x14, 1(%0)\n\tsync.l"
                                 : : "r"(index) : "memory");
        __asm__ __volatile__("sync.l" : : : "memory");
    }
}

void SyncDCache(void *start, void *end)
{
    u_int enabled = suspend_interrupts();

    _sceSDC((u_int)start & ~63U, (u_int)end & ~63U);
    if (enabled)
        EI();
}

void iSyncDCache(void *start, void *end)
{
    _sceSDC((u_int)start & ~63U, (u_int)end & ~63U);
}

void _sceIDC(u_int start, u_int end)
{
    int index;
    u_int tag, address;

    for (index = 0; index < 4096; index += 64) {
        __asm__ __volatile__("sync.l\n\tcache 0x10, 0(%1)\n\tsync.l\n\tmfc0 %0, $28"
                             : "=r"(tag) : "r"(index) : "memory");
        address = (tag & 0xfffff000) + index;
        if (address >= start && address <= end)
            __asm__ __volatile__("sync.l\n\tcache 0x16, 0(%0)\n\tsync.l"
                                 : : "r"(index) : "memory");

        __asm__ __volatile__("sync.l\n\tcache 0x10, 1(%1)\n\tsync.l\n\tmfc0 %0, $28"
                             : "=r"(tag) : "r"(index) : "memory");
        address = (tag & 0xfffff000) + index;
        if (address >= start && address <= end)
            __asm__ __volatile__("sync.l\n\tcache 0x16, 1(%0)\n\tsync.l"
                                 : : "r"(index) : "memory");
        __asm__ __volatile__("sync.l" : : : "memory");
    }
}

void InvalidDCache(void *start, void *end)
{
    u_int enabled = suspend_interrupts();

    _sceIDC((u_int)start & ~63U, (u_int)end & ~63U);
    if (enabled)
        EI();
}

void iInvalidDCache(void *start, void *end)
{
    _sceIDC((u_int)start & ~63U, (u_int)end & ~63U);
}
