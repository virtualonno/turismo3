#include "ee_hw.h"
#include "core/movie/input_dma.h"
#include "core/movie/ipu.h"
#include "core/movie/ipu_dma.h"
#include "core/movie/macroblock.h"
#include "core/system/pdistd_heap.h"

namespace mpeg {

// Waits on the DMAC condition line of coprocessor 0.
inline void waitForDma() {
    ee_wait_dma_idle();
}

void *allocDmaBuffer(unsigned int size) {
    void *data = pdistd::memalign(128, ((size + 63) >> 6) << 6);
    FlushCache(0);
    return data;
}

void freeDmaBuffer(void *data) {
    pdistd::free(data);
}

int selectDma(unsigned status, unsigned mask) {
    unsigned control = *D_PCR;
    unsigned others = ~mask & 0x3ff;
    if (control & others) return 1;
    writeRegister(D_PCR, control | mask);
    writeRegister(D_STAT, status);
    return 0;
}

int transferScratchpad(void *dest, void *src, unsigned size, unsigned skip, unsigned transfer, int flags) {
    int toScratchpad = ((unsigned)dest & 0x70000000) == 0x70000000;
    if (!transfer) {
        writeRegister(toScratchpad ? D9_CHCR : D8_CHCR, 0);
    } else {
        unsigned value = 8;
        writeRegister(toScratchpad ? D9_CHCR : D8_CHCR, value);
        value = (skip >> 4) << 16 & 0xff0000;
        value |= transfer >> 4 & 0xff;
        writeRegister(D_SQWC, value);
    }
    if (toScratchpad) {
        writeRegister(D9_SADR, (unsigned)dest & 0x3fff);
        writeRegister(D9_MADR, (unsigned)src & 0x0fffffff);
        writeRegister(D9_QWC, size >> 4);
        selectDma(0x200, 0x200);
    } else {
        writeRegister(D8_SADR, (unsigned)src & 0x3fff);
        writeRegister(D8_MADR, (unsigned)dest & 0x0fffffff);
        writeRegister(D8_QWC, size >> 4);
        selectDma(0x100, 0x100);
    }
    if ((flags & 1) == 0) {
        FlushCache(0);
        EE_SYNC_L();
    }
    startChannel(toScratchpad ? D9_CHCR : D8_CHCR);
    EIntr();
    waitForDma();
    if (toScratchpad) writeRegister(D_PCR, *D_PCR & ~0x200);
    else writeRegister(D_PCR, *D_PCR & ~0x100);
    return 0;
}

int decodeBlock(CodingFlags *params) {
    int intra = params->flags & Intra;
    if (!intra && !(params->flags & Pattern)) return 2;
    unsigned ctrl = (params->pictureType << 24) & 0x07000000;
    unsigned cmd;
    if (params->alternateScan) ctrl |= 0x00100000;
    ctrl |= (params->intraDcPrecision << 16) & 0x00030000;
    if (params->intraVlcFormat) ctrl |= 0x00200000;
    if (params->qScaleType) ctrl |= 0x00400000;
    waitForIpu();
    writeRegister(IPU_CTRL, ctrl);
    cmd = intra ? 0x28000000 : 0x20000000;
    if (params->resetDc) cmd |= 0x04000000;
    cmd |= (params->quantiserScale << 16) & 0x001f0000;
    if (params->dctType) cmd |= 0x02000000;
    writeRegister(D3_MADR, ((unsigned)params->block & 0x0fffffff) | 0x80000000);
    writeRegister(D3_QWC, 48);
    waitForIdle();
    startChannel(D3_CHCR);
    EIntr();
    ipuCommand(cmd);
    int timeout = 4000000;
    while ((int)*IPU_CTRL < 0 && --timeout > 0) {
        ctrl = *IPU_BP;
        if (((ctrl >> 8) & 0xf) == 0) refillIpu();
    }
    if (!timeout) ctrl = *IPU_CTRL;
    waitForDma();
    ctrl = *IPU_CTRL;
    if (ctrl & 0x8000) return 1;
    return (ctrl & 0x4000) ? 3 : 0;
}

// The IPU converts at most 768 macroblocks per command.
void convertFrame(void *dest, void *src, int count) {
    unsigned char *image = (unsigned char *)dest;
    unsigned char *blocks = (unsigned char *)src;
    stopDma();
    int batches = count / 768;
    int rest = count % 768;
    for (int i = 0; i < batches; ++i) {
        convertBlocks(image, blocks, 768);
        image += 768 * 1024;
        blocks += 768 * 384;
    }
    if (rest) convertBlocks(image, blocks, rest);
    restartDma();
}

void convertBlocks(void *dest, void *src, int count) {
    unsigned command = 0x70000000;
    command |= count & 0x7ff;
    clearBitstream(0);
    writeRegister(D4_CHCR, *D4_CHCR & ~D_CHCR_MOD_M);
    writeRegister(D4_MADR, (unsigned)src & 0x0fffffff);
    unsigned qwc = (unsigned)(count * 384) >> 4;
    writeRegister(D4_QWC, qwc);
    waitForIdle();
    FlushCache(0);
    EE_SYNC_L();
    startChannel(D4_CHCR);
    EIntr();
    writeRegister(D3_MADR, (unsigned)dest & 0x0fffffff);
    qwc = (unsigned)(count * 1024) >> 4;
    writeRegister(D3_QWC, qwc);
    armDecoder();
    startChannel(D3_CHCR);
    EIntr();
    ipuCommand(command);
    waitDecoder();
}

void alignInputByte() {
    waitForIpu();
    unsigned int pos = *(volatile unsigned int *)IPU_BP & 127;
    skipBits(((pos + 7) & 0xf8) - pos);
}

void clearBitstream(int position) {
    waitForIpu();
    ipuCommand(position & 127);
    waitForIpu();
}

inline unsigned bufferedQwc(unsigned bp) {
    return ((bp >> 8) & 15) + ((bp >> 16) & 3);
}

void restoreInputDma(InputBuffer *input) {
    unsigned bp = input->bitPointer;
    if (input->outputAddress && input->outputQwc) {
        writeRegister(D3_MADR, input->outputAddress);
        writeRegister(D3_QWC, input->outputQwc);
        writeRegister(D3_CHCR, input->outputControl | D_CHCR_STR_M);
    }
    clearBitstream(bp);
    unsigned buffered = bufferedQwc(bp);
    unsigned qwc = input->inputQwc + buffered;
    unsigned address = input->inputAddress - buffered * 16;
    if (qwc && address) {
        writeRegister(D4_MADR, address);
        writeRegister(D4_TADR, input->tagAddress);
        writeRegister(D4_QWC, qwc);
        writeRegister(D4_CHCR, input->inputControl | D_CHCR_STR_M);
    }
}

void updateInputDma(InputBuffer *input) {
    stopChannel(D4_CHCR);
    EIntr();
    input->inputAddress = *D4_MADR;
    input->tagAddress = *D4_TADR;
    input->inputQwc = *D4_QWC;
    input->inputControl = *D4_CHCR;
    while (((*IPU_CTRL >> 4) & 15) != 0) {}
    stopChannel(D3_CHCR);
    EIntr();
    input->outputAddress = *D3_MADR;
    input->outputQwc = *D3_QWC;
    input->outputControl = *D3_CHCR;
    input->bitPointer = *IPU_BP;
    input->ipuControl = *IPU_CTRL;
}

void resetIpu() {
    stopChannel(D4_CHCR);
    EIntr();
    writeRegister(D4_QWC, 0);
    writeRegister(D4_MADR, 0);
    writeRegister(D4_TADR, 0);
    stopChannel(D3_CHCR);
    EIntr();
    writeRegister(D3_QWC, 0);
    writeRegister(D3_MADR, 0);
}

unsigned int readBits(int count) {
    unsigned int value = peekBits(count);
    skipBits(count);
    return value;
}

unsigned peekBits(int count) {
    waitForIpu();
    ipuCommand(0x40000000);
    waitForIpu();
    return (unsigned)(*IPU_CMD & 0xffffffffUL) >> (32 - count);
}

unsigned peekStartCode() {
    waitForIpu();
    ipuCommand(0x40000000);
    waitForIpu();
    return (unsigned)(*IPU_CMD & 0xffffffffUL) >> 8;
}

void skipBits(int count) {
    waitForIpu();
    ipuCommand(0x40000000 | (count & 127));
}

void skipByte() {
    writeRegister((volatile unsigned *)IPU_CMD, 0x40000008);
}

} // namespace mpeg
