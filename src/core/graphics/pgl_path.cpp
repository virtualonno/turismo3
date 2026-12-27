#include "ps2_hw.h"
#include "core/graphics/pgl_display.h"
#include "core/movie/ipu_dma.h"
#include <eekernel.h>
#include <eeregs.h>

extern "C" {
int pglWaitForPath(int path) {
    DisplayState &display = pglDisplay;
    int tries = 120;
    int result = 0;
    if (!display.paths[path].pending)
        return 0;

    int tid = GetThreadId();
    DisplayWaitNode node;
    node.threadId = tid;
    DIntr();
    node.next = display.paths[path].waiters;
    display.paths[path].waiters = &node;
    EIntr();

    while (display.paths[path].pending) {
        if (--tries < 0) {
            pglDisplay.paths[path].pending = 0;
            pglDisplay.paths[path].waiters = 0;
            volatile unsigned int *regs = pglDmaChannels[path];
            while (regs[CHANNEL_CHCR] & D_CHCR_STR_M)
                regs[CHANNEL_CHCR] &= ~D_CHCR_STR_M;
            result = -1;
            break;
        }
        SleepThread();
    }

    DIntr();
    DisplayWaitNode *prev = 0;
    DisplayWaitNode *cur = display.paths[path].waiters;
    while (cur) {
        if (cur == &node) {
            if (prev)
                prev->next = node.next;
            else
                display.paths[path].waiters = node.next;
            break;
        }
        prev = cur;
        cur = cur->next;
    }
    EIntr();
    CancelWakeupThread(tid);
    return result;
}

void sendPathPacket(int path, const void *data, int qwc) {
    volatile unsigned int *regs = pglDmaChannels[path];
    pglWaitForPath(path);
    pglDisplay.paths[path].pending = 1;
    regs[CHANNEL_QWC] = qwc;
    unsigned int address = (unsigned int)data;
    unsigned int scratchpad = address & 0x70000000U;
    address &= 0x0fffffffU;
    if (scratchpad == 0x70000000U)
        address |= 0x80000000U;
    regs[CHANNEL_MADR] = address;
    regs[CHANNEL_CHCR] = (regs[CHANNEL_CHCR] & ~0x10fU) | CHANNEL_START_BLOCK;
    EE_SYNC_L();
}
}
