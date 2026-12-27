#include "ee_hw.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_display.h"
#include <eekernel.h>
#include <eeregs.h>

/* Clears the transfer count and sets STR, resuming the chain at its next tag. */
#define START_CHAIN(dma, control) do { \
    (dma)[CHANNEL_QWC] = 0; \
    (dma)[CHANNEL_CHCR] = (control) | D_CHCR_STR_M; \
} while (0)

static inline int finishInterrupt() {
    EE_SYNC_L();
    ee_ei();
    return 1;
}

static inline void resumeGif() {
    volatile unsigned int *dma = D2_CHCR;
    unsigned int control = dma[CHANNEL_CHCR];
    START_CHAIN(dma, control);
    EE_SYNC_L();
}

#define RESUME_VIF1() do { \
    *VIF1_FBRST = 8; \
} while (0)

static inline void resumeVif1() {
    RESUME_VIF1();
}

struct DisplayChainTag {
    union {
        unsigned int packed;
        struct {
            unsigned short qwc;
            unsigned short flags;
        } fields;
    } head;
    unsigned int address;
};

#define TRACE_TRANSFER() do { } while (0)

static inline void checkTransfer() {
    TRACE_TRANSFER();
}

extern "C" {
/* A stalled VIF1 names its reason in the MARK code that raised the interrupt. */
int pglVif1Handler(int cause) {
    DisplayState &display = pglDisplay;
    unsigned int stalled = (*VIF1_STAT >> 11) & 1;
    if (!stalled) {
        resumeVif1();
        return finishInterrupt();
    }
    unsigned int code = *VIF1_CODE;
    if (code & PGL_FENCE_JOIN) {
        if (--display.drawPending >= 0)
            resumeVif1();
        return finishInterrupt();
    }
    if (!(code & PGL_FENCE_WAIT) || --display.gifCount >= 0)
        resumeVif1();
    if (code & PGL_FENCE_SIGNAL) {
        if (++display.drawCount == 0)
            resumeGif();
    }
    return finishInterrupt();
}

int pglGsHandler(int cause) {
    DisplayState &display = pglDisplay;
    *GS_CSR = 2;
    ++display.vif1Count;
    if (display.vif1Count == 2)
        pglStartVif1Path(&display);
    return finishInterrupt();
}

int pglDmaHandler(int path) {
    DisplayState &display = pglDisplay;
    unsigned int control = *pglDmaChannels[path];
    if (((control >> 2) & 3) == 1) {
        switch ((control >> 28) & 7) {
        case 7:
            break;
        case 6:
            if ((control >> 4) & 3)
                break;
            /* fall through */
        default:
            if ((int)control >= 0) {
                display.paths[path].busy = 1;
                break;
            }
            switch (path) {
            case 1:
                if (++display.vif1Count == 2)
                    pglStartVif1Path(&display);
                break;
            case 2:
                if (control & PGL_FENCE_JOIN) {
                    if (++display.drawPending == 0)
                        resumeVif1();
                } else {
                    if (!(control & PGL_FENCE_WAIT) || --display.drawCount >= 0)
                        resumeGif();
                    if (control & PGL_FENCE_SIGNAL) {
                        if (++display.gifCount == 0)
                            resumeVif1();
                    }
                }
                break;
            }
            return finishInterrupt();
        }
    } else if (display.vif1Count == 2) {
        display.vif1Count = 0;
        pglFinishVif1Path(&display);
        return finishInterrupt();
    }
    display.paths[path].pending = 0;
    WAKE_WAITERS(display.paths[path].waiters);
    return finishInterrupt();
}

void pglStartVif1Path(DisplayState *display) {
    volatile unsigned int *dma = D1_CHCR;
    unsigned int control = dma[CHANNEL_CHCR];
    DisplayChainTag *tag = (DisplayChainTag *)((dma[CHANNEL_TADR] & 0x0fffffffU) | 0x20000000U);
    unsigned int qwc = tag->head.fields.qwc;
    display->pathTag = tag;
    unsigned int madr = tag->address;
    *VIF1_STAT = 0x00800000U;
    *(volatile unsigned long *)GS_BUSDIR = 1;
    control &= ~0x10fU;
    control |= D_CHCR_STR_M;
    dma[CHANNEL_QWC] = qwc;
    dma[CHANNEL_MADR] = madr;
    checkTransfer();
    dma[CHANNEL_CHCR] = control;
    EE_SYNC_L();
}

void pglFinishVif1Path(DisplayState *display) {
    unsigned int *tag = (unsigned int *)display->pathTag;
    if (tag[2])
        ((void (*)(unsigned int, unsigned int))tag[2])(tag[1], tag[3]);
    volatile unsigned int *dma = D1_CHCR;
    unsigned int control = dma[CHANNEL_CHCR];
    unsigned int next = ((unsigned int)tag & 0x0fffffffU) + 16;
    *(volatile unsigned long *)GS_BUSDIR = 0;
    *VIF1_STAT = 0;
    control &= 0xfef0;
    control |= CHANNEL_START_CHAIN;
    dma[CHANNEL_QWC] = 0;
    dma[CHANNEL_TADR] = next;
    checkTransfer();
    dma[CHANNEL_CHCR] = control;
    EE_SYNC_L();
    resumeGif();
}
}
