#include "iop/libpdi.h"

void pdiSifInit(void) {
}

void pdiSifReadEE(void *iopDst, void *eeSrc, unsigned int size) {
    sceSifReceiveData rd;

    if (size & 3) {
        size = (size + 3) & ~3;
    }
    while (sceSifGetOtherData(&rd, eeSrc, iopDst, size, 0) < 0) {
    }
    while (sceSifCheckStatRpc(&rd.rpcd) != 0) {
    }
}

static void sifDmaIntrCb(void *arg) {
    pdiWakeupThread((int)arg);
}

void pdiSifWriteEE(void *iopSrc, void *eeDst, unsigned int size) {
    sceSifDmaData dmat;
    int oldstat;
    u_int id;

    if (size & 15) {
        size = (size + 15) & ~15;
    }
    dmat.data = (u_int)iopSrc;
    dmat.addr = (u_int)eeDst;
    dmat.size = size;
    dmat.mode = 0;
    do {
        CpuSuspendIntr(&oldstat);
        id = sceSifSetDmaIntr(&dmat, 1, sifDmaIntrCb, (void *)GetThreadId());
        CpuResumeIntr(oldstat);
    } while (id == 0);
    pdiSleepThread();
}

int pdiSifReadToRingBuf(PdiSifStream *stream) {
    PdiRingBuf *rb = stream->ringBuf;
    int remain;
    unsigned int eeAddr;

    rb->hasWriteJmp = 1;
    if (setjmp(rb->writeJmp) != 0) {
        return -1;
    }
    remain = stream->size;
    eeAddr = stream->eeAddr;
    while (remain != 0) {
        int block = stream->chunkSize;
        int left;

        if (remain < block) {
            block = remain;
        }
        pdiRingBufWaitWrite(rb, block);
        left = block;
        while (left != 0) {
            int linear = pdiRingBufGetWritableLinear(rb);
            if (left < linear) {
                linear = left;
            }
            if (linear == 0) {
                return 0;
            }
            left -= linear;
            pdiSifReadEE(pdiRingBufGetWritePtr(rb), (void *)eeAddr, linear);
            pdiRingBufCommitWrite(rb, linear);
        }
        remain -= block;
        eeAddr += block;
    }
    return 0;
}

int pdiSifWriteFromRingBuf(PdiSifStream *stream) {
    PdiRingBuf *rb = stream->ringBuf;
    int remain;
    unsigned int eeAddr;

    rb->hasReadJmp = 1;
    if (setjmp(rb->readJmp) != 0) {
        return -1;
    }
    remain = stream->size;
    eeAddr = stream->eeAddr;
    while (remain != 0) {
        int block = stream->chunkSize;
        int left;

        if (remain < block) {
            block = remain;
        }
        pdiRingBufWaitRead(rb, block);
        left = block;
        while (left != 0) {
            int linear = pdiRingBufGetReadableLinear(rb);
            if (left < linear) {
                linear = left;
            }
            if (linear == 0) {
                return 0;
            }
            left -= linear;
            pdiSifWriteEE(pdiRingBufGetReadPtr(rb), (void *)eeAddr, linear);
            pdiRingBufCommitRead(rb, linear);
        }
        remain -= block;
        eeAddr += block;
    }
    return 0;
}

void pdiSifReadThread(void *arg) {
    PdiSifStream *stream = (PdiSifStream *)arg;

    pdiSifReadToRingBuf(stream);
    pdiExitJoinThread(&stream->thread);
}

void pdiSifWriteThread(void *arg) {
    PdiSifStream *stream = (PdiSifStream *)arg;

    pdiSifWriteFromRingBuf(stream);
    pdiExitJoinThread(&stream->thread);
}
