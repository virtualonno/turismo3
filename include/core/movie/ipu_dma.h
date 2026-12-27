#ifndef CORE_MOVIE_IPU_DMA_H
#define CORE_MOVIE_IPU_DMA_H

#include "core/movie/ipu.h"
#include "core/movie/picture.h"

#include <eekernel.h>

namespace mpeg {

enum { FromIpu = 3, ToIpu = 4, DmaPending = 1, IpuPending = 4 };

// Suspend the DMAC while changing STR. Stopping preserves the prior
// suspend bit; starting a transfer always releases it.
inline unsigned suspendDma() {
    DIntr();
    unsigned enable = *D_ENABLER;
    writeRegister(D_ENABLEW, enable | 0x10000);
    return enable;
}

// Both channel operations leave interrupts disabled for the caller.
inline void startChannel(volatile unsigned *channel) {
    unsigned enable = suspendDma();
    writeRegister(channel, *channel | D_CHCR_STR_M);
    writeRegister(D_ENABLEW, enable & ~0x10000);
}

inline void stopChannel(volatile unsigned *channel) {
    unsigned enable = suspendDma();
    writeRegister(channel, *channel & ~D_CHCR_STR_M);
    writeRegister(D_ENABLEW, enable);
}

// D_STAT acknowledges in the low half and toggles masks in the high half.
inline void maskChannel(int channel) {
    unsigned status = *D_STAT;
    writeRegister(D_STAT, 1 << channel);
    if (status & (0x10000 << channel)) writeRegister(D_STAT, 0x10000 << channel);
}

inline void enableOutputInterrupt() {
    unsigned status = *D_STAT;
    if (status & (1 << FromIpu)) writeRegister(D_STAT, 1 << FromIpu);
    if (!(status & (0x10000 << FromIpu))) writeRegister(D_STAT, 0x10000 << FromIpu);
    writeRegister(D_ENABLEW, 0);
}

inline void disableIpuInterrupts() {
    DisableIntc(INTC_IPU);
    maskChannel(FromIpu);
    maskChannel(ToIpu);
}

inline void exitInterrupt() {
    EE_SYNC_L();
    __asm__ volatile("ei");
}

// Poll without invoking the input callback.
inline void waitForIdle() {
    while ((int)*IPU_CTRL < 0) {}
}

int selectDma(unsigned status, unsigned mask);
void resetIpu();
void resetBitstream();
void clearBitstream(int position);
void stopDma();
void restartDma();
void initDecoder(int mode);
void shutdownDecoder();
void convertFrame(void *dest, void *src, int count);
void convertBlocks(void *dest, void *src, int count);
void armDecoder();
void waitDecoder();
int handleIpu(int, void *, void *);
int handleOutput(int, void *, void *);

} // namespace mpeg

#endif
