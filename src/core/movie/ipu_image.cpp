#include "ee_hw.h"
#include "core/movie/ipu.h"
#include "core/movie/ipu_dma.h"
#include "core/movie/ipu_image.h"
#include "core/movie/macroblock.h"
#include <eekernel.h>

namespace mpeg {

void waitDecoder() {
    DIntr();
    DecoderState *state = &decoderState;
    while (state->flags) {
        EIntr();
        SleepThread();
        DIntr();
    }
    EIntr();
}

void setDecoderThread(int thread) {
    decoderState.thread = thread;
}

int readMacroblockType(int type) {
    waitForIpu();
    unsigned control = *IPU_CTRL;
    control = (control & ~0x07000000) | (((unsigned)type << 24) & 0x07000000);
    writeRegister(IPU_CTRL, control);
    waitForIpu();
    control = 0x34000000;
    ipuCommand(control);
    waitForIpu();
    return *IPU_CMD & 0xffff;
}

int readAddressIncrement() {
    int increment = 0;
    int code;
    while ((code = peekBits(11)) < 24) {
        if (code != 15) increment += 33;
        skipBits(11);
    }
    if (code >= 1024) {
        skipBits(1);
        return increment + 1;
    }
    waitForIpu();
    ipuCommand(0x30000000);
    waitForIpu();
    return increment + (int)(*IPU_CMD & 0xffff);
}

int readMotionCode() {
    waitForIpu();
    ipuCommand(0x38000000);
    waitForIpu();
    return (short)(*IPU_CMD & 0xffff);
}

int readDifferential() {
    waitForIpu();
    ipuCommand(0x3c000000);
    waitForIpu();
    return (short)(*IPU_CMD & 0xffff);
}
#if GT3_DUAL_MPEG_RPC
static int imageThread, imageIpuHandler, imageDmaHandler;
static volatile int imagePending;

void decodeImage(unsigned char *dest, IpuImage *image) {
    unsigned bytes = image->bytes;
    int size = image->width * image->height * 4;
    unsigned char flags = image->flags;
    disableIpuInterrupts();
    imageIpuHandler = AddIntcHandler2(INTC_IPU, imageIpuInterrupt, 0, 0);
    imageDmaHandler = AddDmacHandler2(FromIpu, imageDmaInterrupt, 0, 0);
    resetIpu();
    resetBitstream();
    clearBitstream(0);
    writeRegister(D4_CHCR, *D4_CHCR & ~D_CHCR_MOD_M);
    writeRegister(D4_MADR, (unsigned)image & 0x0fffffff);
    writeRegister(D4_QWC, ((bytes + 15) >> 4) + 1);
    FlushCache(0);
    EE_SYNC_L();
    imagePending = DmaPending | IpuPending;
    imageThread = GetThreadId();
    startChannel(D4_CHCR);
    EIntr();

    int received = receiveImage(dest, size);
    unsigned char *next = dest + received;
    int remaining = size - received;
    waitForIdle();
    for (int i = sizeof(IpuImage) - 1; i >= 0; --i) skipByte();
    // IDEC takes the DCT bit in its command, not the control register.
    writeRegister(IPU_CTRL, (flags & ~4) << 16);
    waitForIdle();
    EnableIntc(INTC_IPU);
    unsigned dct = flags >> 2;
    ipuCommand(0x10010000 | ((dct & 1) << 24));
    DIntr();
    for (;;) {
        while (imagePending) {
            EIntr();
            SleepThread();
            DIntr();
        }
        if (!remaining) break;
        imagePending |= DmaPending;
        received += receiveImage(next, remaining);
        next = dest + received;
        remaining = size - received;
    }
    EIntr();
    resetIpu();
    resetBitstream();
    disableIpuInterrupts();
    RemoveIntcHandler(INTC_IPU, imageIpuHandler);
    RemoveDmacHandler(FromIpu, imageDmaHandler);
}

int receiveImage(unsigned char *dest, unsigned bytes) {
    stopChannel(D3_CHCR);
    EIntr();
    writeRegister(D3_MADR, (unsigned)dest & 0x0fffffff);
    int qwc = bytes >> 4;
    if (qwc > 0x8c00) qwc = 0x8c00;
    writeRegister(D3_QWC, qwc);
    enableOutputInterrupt();
    startChannel(D3_CHCR);
    EIntr();
    return qwc << 4;
}

int imageDmaInterrupt(int, void *, void *) {
    imagePending &= ~DmaPending;
    iWakeupThread(imageThread);
    maskChannel(FromIpu);
    exitInterrupt();
    return 0;
}

int imageIpuInterrupt(int, void *, void *) {
    imagePending &= ~IpuPending;
    iWakeupThread(imageThread);
    iDisableIntc(INTC_IPU);
    exitInterrupt();
    return 0;
}
#endif

} // namespace mpeg
