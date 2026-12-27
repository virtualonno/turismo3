#include "ps2_hw.h"
#include "core/graphics/pgl_display.h"
#include "core/movie/ipu_dma.h"
#include <eekernel.h>
#include <eeregs.h>

extern "C" {
void pglSendChain(int path, const void *tag) {
    volatile unsigned int *regs = pglDmaChannels[path];
    pglWaitForPath(path);
    pglDisplay.paths[path].pending = 1;
    regs[CHANNEL_QWC] = 0;
    unsigned int address = (unsigned int)tag;
    unsigned int scratchpad = address & 0x70000000U;
    address &= 0x0fffffffU;
    if (scratchpad == 0x70000000U)
        address |= 0x80000000U;
    regs[CHANNEL_TADR] = address;
    regs[CHANNEL_CHCR] = (regs[CHANNEL_CHCR] & 0xfec0U) | CHANNEL_START_CHAIN;
    EE_SYNC_L();
}
}
