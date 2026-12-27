#include "core/movie/ipu_dma.h"
#include "core/movie/picture.h"
#include <string.h>

namespace mpeg {

CallbackSlot ipuCallbacks[5] = { 0 };
DecoderState decoderState __attribute__((section(".bss"))) = { 0 };

void waitForIpu() {
    while ((int)*IPU_CTRL < 0) {
        if (((*IPU_BP >> 8) & 15) == 0) refillIpu();
    }
}

void initDecoder(int mode) {
    DecoderState *state = &decoderState;
    state->mode = mode;
    disableIpuInterrupts();
    state->ipuHandler = AddIntcHandler2(INTC_IPU, handleIpu, 0, state);
    state->dmaHandler = AddDmacHandler2(FromIpu, handleOutput, 0, state);
    selectDma(1 << FromIpu, 1 << FromIpu);
    SemaParam param;
    param.initCount = 0;
    param.maxCount = 1;
    state->semaphore = CreateSema(&param);
}

void shutdownDecoder() {
    DecoderState *state = &decoderState;
    disableIpuInterrupts();
    RemoveIntcHandler(INTC_IPU, state->ipuHandler);
    RemoveDmacHandler(FromIpu, state->dmaHandler);
    writeRegister(D_PCR, *D_PCR & ~(1 << FromIpu));
    DeleteSema(state->semaphore);
    memset(state, 0, sizeof(*state));
}

IpuCallback setCallback(int index, IpuCallback callback, void *context) {
    ipuCallbacks[index].callback = callback;
    ipuCallbacks[index].context = context;
    return callback;
}

void removeCallback(IpuCallback callback) {
    for (int i = 0; i < 5; ++i) {
        if (callback == ipuCallbacks[i].callback) {
            ipuCallbacks[i].context = 0;
            ipuCallbacks[i].callback = 0;
            return;
        }
    }
}

void refillIpu() {
    CallbackSlot *slot = ipuCallbacks;
    while (((*IPU_BP >> 8) & 15) == 0)
        slot->callback(slot->context, 0);
}

void stopDma() {
    ipuCallbacks[1].callback(ipuCallbacks[1].context, 0);
}

void restartDma() {
    ipuCallbacks[2].callback(ipuCallbacks[2].context, 0);
}

int handleIpu(int, void *context, void *) {
    DecoderState *state = (DecoderState *)context;
    state->flags &= ~IpuPending;
    iWakeupThread(state->thread);
    iDisableIntc(INTC_IPU);
    exitInterrupt();
    return 0;
}

int handleOutput(int, void *context, void *) {
    DecoderState *state = (DecoderState *)context;
    state->flags &= ~DmaPending;
    iWakeupThread(state->thread);
    maskChannel(FromIpu);
    exitInterrupt();
    return 0;
}

} // namespace mpeg
