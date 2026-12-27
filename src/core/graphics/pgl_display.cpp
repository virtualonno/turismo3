#include "ps2_hw.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_display.h"
#include "core/graphics/pgl_state.h"
#include <eekernel.h>
#include <eeregs.h>
#include <libgraph.h>
#include <string.h>

extern "C" {
/* The VU1 program is stored scrambled; pglDecodeMicrocode restores it in place. */
unsigned char pglMicrocode[15784] __attribute__((aligned(8))) = {
#include "content/pgl_vu1.inc"
};

unsigned char pglVu0Microcode[920] __attribute__((section(".rdata"), aligned(16))) = {
#include "content/pgl_vu0.inc"
};

unsigned char pglInitialized __attribute__((aligned(4), section(".sdata"))) = 0;
}

DisplayState pglDisplay __attribute__((section(".bss"))) = {};

extern "C" {
void setDisplayCrt(short reset, short interlace, short mode, short frame);
void pglInitDma();
void pglLoadMicrocode(int path, int vuAddr, int size, const void *data);
void pglDecodeMicrocode(unsigned char *bytes, int size);
void pglWaitField();
int pglVblankHandler(int cause);
int pglVif1Handler(int cause);
int pglGsHandler(int cause);
void pglSetCrt(int interlace, int mode, int frame);
void pglDisplayRect(int x, int y, int width, int height);
void pglDisplayOffset(int x, int y);
void pglResetPaths();

/* The GS cannot read its interrupt mask back, so the display keeps a copy. */
#define SET_INTERRUPT_MASK(mask) do { \
        pglDisplay.interruptMask = (mask); \
        *(unsigned long *)GS_IMR = pglDisplay.interruptMask; \
    } while (0)

void pglInitDisplay(unsigned char reset, int interlace, int mode, int frame) {
    DisplayState &state = pglDisplay;
    PglState *pgl = pglContext();
    if (pglInitialized == 1)
        return;
    memset(&state, 0, sizeof(state));
    pglSetCrt(interlace, mode, frame);
    if (reset) {
        pglWaitField();
        setDisplayCrt(0, interlace, mode, frame);
    } else {
        *GS_CSR = 0x100;
    }
    state.revision = (*GS_CSR >> 16) & 0xff;
    SET_INTERRUPT_MASK(~0x200L);
    *GS_CSR = 2;
    pglDisplayOffset(640, 448);
    pglDisplayRect(0, 0, 640, 448);
    pglResetPaths();
    pglInitDma();
    pglDecodeMicrocode(pglMicrocode, sizeof(pglMicrocode));
    state.vblankCallback = 0;
    state.vblankHandler = AddIntcHandler(INTC_VBLANK_S, pglVblankHandler, 0);
    state.handlers[1] = AddIntcHandler(INTC_VIF1, pglVif1Handler, 0);
    state.handlers[2] = AddIntcHandler(INTC_GS, pglGsHandler, 0);
    EnableIntc(INTC_VBLANK_S);
    EnableIntc(INTC_VIF1);
    EnableIntc(INTC_GS);
    pglInitState(pgl);
    pglLoadMicrocode(0, 0, sizeof(pglVu0Microcode), pglVu0Microcode);
    pglLoadMicrocode(1, 0, sizeof(pglMicrocode), pglMicrocode);
    /* Restarts both performance counters. */
    EE_RESTART_PERF_COUNTERS(0x8003783e);
    pglInitialized = 1;
}
}
