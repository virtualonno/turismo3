#include "core/graphics/pgl_display.h"
#include <eekernel.h>
#include <eeregs.h>

char attributeStack[4096] = { 0 };
volatile unsigned int *pglDmaChannels[3] = {D0_CHCR, D1_CHCR, D2_CHCR};

extern "C" {
void pglInitPath(int path, int control) {
    volatile unsigned int *regs = pglDmaChannels[path];
    regs[0x00 / 4] = control;
    regs[0x10 / 4] = 0;
    regs[0x30 / 4] = 0;
    regs[0x40 / 4] = 0;
    regs[0x50 / 4] = 0;
    regs[0x80 / 4] = 0;
    pglDisplay.paths[path].pending = 0;
    pglDisplay.paths[path].busy = 0;
    SemaParam param;
    param.initCount = 1;
    param.maxCount = 1;
    pglDisplay.paths[path].semaphore = CreateSema(&param);
}

void pglInitDma() {
    DisplayState &display = pglDisplay;
    pglInitPath(0, 0x40);
    pglInitPath(1, 0xc0);
    pglInitPath(2, 0x80);
    *D_STAT &= 0x00070007U;
    *D_PCR &= 0x7ff8fff8U;
    *D_CTRL |= 1;
    EE_SYNC_L();
    display.dmaHandlers[0] = AddDmacHandler(0, pglDmaHandler, 0);
    display.dmaHandlers[1] = AddDmacHandler(1, pglDmaHandler, 0);
    display.dmaHandlers[2] = AddDmacHandler(2, pglDmaHandler, 0);
    EnableDmac(0);
    EnableDmac(1);
    EnableDmac(2);
}

void pglAcquirePath(int path) { WaitSema(pglDisplay.paths[path].semaphore); }
void pglReleasePath(int path) { SignalSema(pglDisplay.paths[path].semaphore); }
}
