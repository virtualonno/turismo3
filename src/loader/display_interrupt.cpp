#include "ee_hw.h"
#include "loader/display_state.h"
#include <eekernel.h>
#include <eeregs.h>

namespace Display {

static signed char decoded = 0;
static unsigned int seed = 0x32277070;

int field() {
    Context *ctx = DISPLAY_CONTEXT;
    if (controller.frame != 1)
        return 0;
    if (ctx->interlaced)
        return 9;
    return !ctx->parity ? 3 : 4;
}

void setColor(float red, float green, float blue) {
    setColor(packColor(red, green, blue, 1.0f, 255.0f));
}

unsigned int nextRandom() {
    seed = (Register)seed * 0x5d588b65U + 1;
    return seed;
}

void decodeMicrocode(unsigned char *bytes, int size) {
    if (!decoded) {
        for (int i = 0; i < size; ++i)
            *bytes++ ^= nextRandom();
        decoded = 1;
    }
}

void flushAllRegisters() {
    Context *ctx = DISPLAY_CONTEXT;
    ctx->dirty = allRegisters;
    flushRegisters();
}

void flushRegisters() {
    Context *ctx = DISPLAY_CONTEXT;
    if (!ctx->inPacket && !ctx->inContext) {
        ctx->dirty = 0;
        return;
    }
    unsigned int *base = (unsigned int *)ctx->cursor;
    int qwc = ctx->flushDirtyRegisters((RegisterWrite *)(base + 8));
    if (qwc) {
        int total = qwc + 1;
        base[0] = 0x10000000U | total;
        base[1] = 0;
        base[2] = 0x11000000U;
        base[3] = 0x50000000U | total;
        GIF_SET64((RegisterWrite *)(base + 4), (Register)(unsigned int)(qwc | 0x8000) | (0x8000ULL << 45), 14);
        ctx->cursor = (unsigned char *)((RegisterWrite *)base + (qwc + 2));
    }
}

// Clear the transfer count and set STR, resuming the chain at its next tag.
#define START_CHAIN(dma, control) do { \
    (dma)[0x20 / 4] = 0; \
    (dma)[0x00 / 4] = (control) | 0x100; \
} while (0)

// Cancel the stall that holds VIF1. The loop this statement macro opens is still
// visible as alignment padding in dmaInterruptHandler().
#define RESUME_VIF1() do { \
    *VIF1_FBRST = 8; \
} while (0)

#define WAKE_WAITERS(list) do { \
    for (WaitNode *node = (list); node; node = node->next) \
        iWakeupThread(node->threadId); \
} while (0)

// Diagnostics compiled out of this build.
#define TRACE_TRANSFER() do { } while (0)

// Called once a channel's registers are set, just before it is started. Only the
// call site survives in the code; the name and purpose here are inferred.
static inline void checkTransfer() {
    TRACE_TRANSFER();
}

// A source chain tag: transfer count and tag id share the first word.
struct ChainTag {
    union {
        unsigned int packed;
        struct {
            unsigned short qwc, id;
        } fields;
    } head;
    unsigned int address;
};

static inline int finishInterrupt() {
    EE_SYNC_L();
    ee_ei();
    return 1;
}

static inline void resumeGif() {
    volatile unsigned int *dma = D2_CHCR;
    unsigned int control = dma[0x00 / 4];
    START_CHAIN(dma, control);
    EE_SYNC_L();
}

// Read a performance counter and restart it.
#define TAKE_COUNTER(index, count) EE_TAKE_PERF_COUNTER(index, count)

int vblankHandler(int cause) {
    Controller &state = controller;
    Register cycles, events;
    TAKE_COUNTER(0, cycles);
    TAKE_COUNTER(1, events);
    state.cycles[0] += cycles;
    state.cycles[1] += events;
    state.currentField = (*GS_CSR >> 13) & 1;
    ++controller.vblankCount;
    if (state.vblankCallback)
        state.vblankCallback((int)controller.vblankCount);
    WAKE_WAITERS(state.vblankWaiters);
    for (int i = 0; i < 3; ++i)
        WAKE_WAITERS(state.channel[i].waiters);
    return finishInterrupt();
}

// A stalled VIF1 names its reason in the MARK code that raised the interrupt.
int vif1Handler(int cause) {
    Controller &state = controller;
    unsigned int stalled = (*VIF1_STAT >> 11) & 1;
    if (!stalled) {
        RESUME_VIF1();
        return finishInterrupt();
    }
    unsigned int code = *VIF1_CODE;
    if (code & 0x40000) {
        if (--state.d2Pending >= 0)
            RESUME_VIF1();
        return finishInterrupt();
    }
    if (!(code & 0x10000) || --state.gifCount >= 0)
        RESUME_VIF1();
    if (code & 0x20000) {
        if (++state.d2Count == 0)
            resumeGif();
    }
    return finishInterrupt();
}

int gsHandler(int cause) {
    Controller &state = controller;
    *GS_CSR = 2;
    ++state.vif1Count;
    if (state.vif1Count == 2)
        state.startVif1Path();
    return finishInterrupt();
}

int dmaInterruptHandler(int channel) {
    Controller &state = controller;
    unsigned int control = *dmaChannels[channel];
    if (((control >> 2) & 3) == 1) {
        switch ((control >> 28) & 7) {
        case 7:
            break;
        case 6:
            if ((control >> 4) & 3)
                break;
            // fall through
        default:
            if ((int)control >= 0) {
                state.channel[channel].busy = 1;
                break;
            }
            switch (channel) {
            case 1:
                if (++state.vif1Count == 2)
                    state.startVif1Path();
                break;
            case 2:
                if (control & 0x40000) {
                    if (++state.d2Pending == 0)
                        RESUME_VIF1();
                } else {
                    if (!(control & 0x10000) || --state.d2Count >= 0)
                        resumeGif();
                    if (control & 0x20000) {
                        if (++state.gifCount == 0)
                            RESUME_VIF1();
                    }
                }
                break;
            }
            return finishInterrupt();
        }
    } else if (state.vif1Count == 2) {
        state.vif1Count = 0;
        state.finishVif1Path();
        return finishInterrupt();
    }
    state.channel[channel].pending = 0;
    WAKE_WAITERS(state.channel[channel].waiters);
    return finishInterrupt();
}

// Turn the FIFO around to receive, then transfer the block the current tag
// describes in normal mode. The tag is read through its uncached mirror.
void Controller::startVif1Path() {
    volatile unsigned int *dma = D1_CHCR;
    unsigned int control = dma[0x00 / 4];
    ChainTag *tag = (ChainTag *)((dma[0x30 / 4] & 0x0fffffffU) | 0x20000000U);
    unsigned int qwc = tag->head.fields.qwc;
    vif1Tag = tag;
    unsigned int madr = tag->address;
    *VIF1_STAT = 0x00800000U;
    *(volatile Register *)GS_BUSDIR = 1;
    control &= ~0x10fU;
    control |= 0x100U;
    dma[0x20 / 4] = qwc;
    dma[0x10 / 4] = madr;
    checkTransfer();
    dma[0x00 / 4] = control;
    EE_SYNC_L();
}

// Run the callback stored in the received block's tag, turn the FIFO back
// around and resume the chain at the following tag.
void Controller::finishVif1Path() {
    unsigned int *tag = (unsigned int *)vif1Tag;
    if (tag[2])
        ((void (*)(unsigned int, unsigned int))tag[2])(tag[1], tag[3]);
    volatile unsigned int *dma = D1_CHCR;
    unsigned int control = dma[0x00 / 4];
    unsigned int next = ((unsigned int)tag & 0x0fffffffU) + 16;
    *(volatile Register *)GS_BUSDIR = 0;
    *VIF1_STAT = 0;
    control &= 0xfef0;
    control |= 0x10000105;
    dma[0x20 / 4] = 0;
    dma[0x30 / 4] = next;
    checkTransfer();
    dma[0x00 / 4] = control;
    EE_SYNC_L();
    resumeGif();
}

void sendDmaChain(int channel, const void *tag) {
    volatile unsigned int *regs = dmaChannels[channel];
    syncDma(channel);
    controller.channel[channel].pending = 1;
    regs[0x20 / 4] = 0;
    unsigned int addr = (unsigned int)tag;
    unsigned int spr = addr & 0x70000000U;
    addr &= 0x0fffffffU;
    if (spr == 0x70000000U)
        addr |= 0x80000000U;
    regs[0x30 / 4] = addr;
    regs[0x00 / 4] = (regs[0x00 / 4] & 0xfec0U) | 0x10000105U;
    ee_sync();
}

void Context::updateFog() {
    int limit = fogExtended ? 830 : 800;
    if (fogEnabled) {
        switch ((unsigned int)fogMode) {
        case 1:
            if (!fogSubMode)
                limit += 20;
            else
                limit += 10;
            break;
        case 2:
            if (!fogSubMode)
                limit += 10;
            else
                limit += 20;
            break;
        case 3:
            limit = 0;
            break;
        }
    }
    program = limit;
}

}

// Scale the four channels by 129/256, each in a 16-bit lane, so that 255 becomes
// the GS unity value of 128. The original alpha byte is kept.
void Display::setColor(unsigned int rgba) {
    Context *ctx = DISPLAY_CONTEXT;
    ctx->color = rgba;
    Register lanes;
    unsigned int scaled;
    __asm__ volatile("pextlb %0, $0, %2\n\t"
                     "dsll %1, %0, 7\n\t"
                     "daddu %1, %1, %0\n\t"
                     "dsrl %1, %1, 8"
                     : "=&r"(scaled), "=&r"(lanes) : "r"(rgba));
    unsigned int merged = 0xff000000U;
    EE_PPACB_ZERO(scaled, lanes);
    rgba &= merged;
    __asm__ volatile("nor %0, %0, $0\n\t"
                     "and %0, %1, %0\n\t"
                     "or %0, %0, %2"
                     : "+r"(merged) : "r"(scaled), "r"(rgba));
    ctx->scaledColor = merged;
    if (ctx->colorMaterial)
        applyColorMaterial(ctx->colorFace, ctx->colorProperty, rgba);
}

namespace Display {

// Convert four channels to bytes. Red, green and blue take the caller's scale and
// alpha takes 128; each is clamped to 0..255 and rounded to nearest.
unsigned int packColor(float red, float green, float blue, float alpha, float scale) {
    unsigned int r, g, b, a;
    __asm__ volatile("mul.s %0, %0, %5\n\t"
                     "lui %4, 0x4300\n\t"
                     "mul.s %1, %1, %5\n\t"
                     "mtc1 %4, $f1\n\t"
                     "mul.s %2, %2, %5\n\t"
                     "mtc1 $0, $f0\n\t"
                     "mul.s %3, %3, $f1\n\t"
                     "lui %4, 0x3f00\n\t"
                     "max.s %0, %0, $f0\n\t"
                     "mtc1 %4, $f1\n\t"
                     "max.s %1, %1, $f0\n\t"
                     "lui %4, 0x437f\n\t"
                     "max.s %2, %2, $f0\n\t"
                     "mtc1 %4, $f2\n\t"
                     "max.s %3, %3, $f0\n\t"
                     "add.s %0, %0, $f1\n\t"
                     "add.s %1, %1, $f1\n\t"
                     "add.s %2, %2, $f1\n\t"
                     "add.s %3, %3, $f1\n\t"
                     "min.s %0, %0, $f2\n\t"
                     "min.s %1, %1, $f2\n\t"
                     "min.s %2, %2, $f2\n\t"
                     "min.s %3, %3, $f2\n\t"
                     "cvt.w.s %0, %0\n\t"
                     "cvt.w.s %1, %1\n\t"
                     "cvt.w.s %2, %2\n\t"
                     "cvt.w.s %3, %3"
                     : "+f"(red), "+f"(green), "+f"(blue), "+f"(alpha), "=&r"(r)
                     : "f"(scale)
                     : "$f0", "$f1", "$f2");
    EE_MFC1_4(r, g, b, a, red, green, blue, alpha);
    g <<= 8;
    b <<= 16;
    a <<= 24;
    r |= g;
    r |= b;
    return r | a;
}

} // namespace Display
