#include "ps2_hw.h"
#include "core/graphics/pgl_display.h"
#include <eekernel.h>
#include <eeregs.h>

extern "C" {
/* Drains the VIF1, VU1 and GIF paths against a single timeout. */
void flushTexturePath() {
    int timeout = 0x1000000;
    pglWaitForPath(1);
    pglWaitForPath(2);
    while (*VIF1_STAT & 0x1f000003) {
        if (--timeout < 0)
            *VIF1_FBRST = 1;
    }
    unsigned int status;
    VU0_CFC2_STATUS(status);
    while (status & 0x100) {
        if (--timeout < 0) {
            VU0_CFC2_FBRST(status);
            status |= 0x200;
            VU0_CTC2_FBRST(status);
        }
        VU0_CFC2_STATUS(status);
    }
    while (*GIF_STAT & 0xc00) {
        if (--timeout < 0) {
            *GIF_CTRL = 1;
            *GIF_MODE = 4;
        }
    }
}

void pglWaitVblank() {
    DisplayState &display = pglDisplay;
    int tid = GetThreadId();
    DisplayWaitNode node;
    node.threadId = tid;
    DIntr();
    node.next = display.vblankWaiters;
    display.vblankWaiters = &node;
    unsigned long count = display.vblankCount;
    EIntr();

    while (count == display.vblankCount)
        SleepThread();

    DIntr();
    DisplayWaitNode *prev = 0;
    DisplayWaitNode *cur = display.vblankWaiters;
    while (cur) {
        if (cur == &node) {
            if (prev)
                prev->next = node.next;
            else
                display.vblankWaiters = node.next;
            break;
        }
        prev = cur;
        cur = cur->next;
    }
    EIntr();
    CancelWakeupThread(tid);
}
}
