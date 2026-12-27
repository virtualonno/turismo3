#include "core/graphics/pgl_display.h"
#include <eekernel.h>

extern "C" {
void pglLoadMicrocode(int path, int vuAddr, int size, const void *data) {
    unsigned int tags[64];
    unsigned int addr = (unsigned int)data;
    unsigned int spr = addr & 0x70000000U;
    addr &= 0x0fffffffU;
    if (spr == 0x70000000U)
        addr |= 0x80000000U;

    /* MPG counts 64-bit instructions; a zero count encodes 256. */
    const unsigned long *code = (const unsigned long *)addr;
    int remaining = ((size + 15) >> 4) << 1;
    unsigned int *p = tags;
    while (remaining) {
        int chunk = remaining < 257 ? remaining : 256;
        p[0] = 0x30000000U | (chunk >> 1);
        p[1] = (unsigned int)code & 0x0fffffffU;
        p[2] = 0x10000000U;
        p[3] = 0x4a000000U | ((chunk & 0xff) << 16) | vuAddr;
        code += chunk;
        vuAddr += chunk;
        remaining -= chunk;
        p += 4;
    }
    p[0] = 0x70000000U;
    p[1] = 0;
    p[2] = 0;
    p[3] = 0;
    EE_SYNC_L();
    FlushCache(0);
    pglAcquirePath(path);
    pglSendChain(path, tags);
    pglWaitForPath(path);
    pglReleasePath(path);
}
}
