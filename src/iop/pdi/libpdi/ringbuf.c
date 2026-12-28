#include "iop/libpdi.h"

static int waitRingBuf(PdiRingBuf *rb, int minFree, int minUsed, int *waitSlot) {
    int thid = GetThreadId();

    for (;;) {
        int ok;
        int needWait;

        if (WaitSema(rb->sema) != 0) {
            return 0;
        }
        ok = 0;
        needWait = 0;
        if (!rb->aborted) {
            ok = 1;
            if (!rb->eof) {
                int freeSpace = rb->bufSize - rb->used;
                needWait = (freeSpace < minFree);
                if (rb->used < minUsed) {
                    needWait = 1;
                }
                if (needWait) {
                    *waitSlot = thid;
                }
            }
        }
        if (SignalSema(rb->sema) != 0) {
            return 0;
        }
        if (!ok) {
            return 0;
        }
        if (!needWait) {
            return 1;
        }
        pdiSleepThread();
    }
}

static void wakeWaiter(int *slot) {
    int oldstat;
    int thid;

    CpuSuspendIntr(&oldstat);
    thid = *slot;
    *slot = 0;
    CpuResumeIntr(oldstat);
    if (thid) {
        pdiWakeupThread(thid);
    }
}

void pdiRingBufInit(PdiRingBuf *rb, void *buf, int size) {
    memset(rb, 0, sizeof(PdiRingBuf));
    rb->sema = pdiCreateSema(1);
    rb->buf = (unsigned char *)buf;
    rb->bufSize = size;
}

void pdiRingBufDestroy(PdiRingBuf *rb) {
    int oldstat;
    int sema;

    WaitSema(rb->sema);
    rb->aborted = 1;
    rb->eof = 1;
    SignalSema(rb->sema);
    CpuSuspendIntr(&oldstat);
    sema = rb->sema;
    rb->sema = 0;
    CpuResumeIntr(oldstat);
    if (sema > 0) {
        pdiDeleteSema(sema);
    }
    wakeWaiter(&rb->writeWaitThid);
    wakeWaiter(&rb->readWaitThid);
}

void pdiRingBufReset(PdiRingBuf *rb) {
    WaitSema(rb->sema);
    rb->used = 0;
    rb->writeWaitThid = 0;
    rb->readWaitThid = 0;
    rb->writePos = 0;
    rb->readPos = 0;
    SignalSema(rb->sema);
}

void pdiRingBufAbort(PdiRingBuf *rb) {
    WaitSema(rb->sema);
    rb->aborted = 1;
    wakeWaiter(&rb->writeWaitThid);
    wakeWaiter(&rb->readWaitThid);
    SignalSema(rb->sema);
}

void pdiRingBufSetEof(PdiRingBuf *rb) {
    WaitSema(rb->sema);
    rb->eof = 1;
    wakeWaiter(&rb->writeWaitThid);
    wakeWaiter(&rb->readWaitThid);
    SignalSema(rb->sema);
}

void pdiRingBufWaitEof(PdiRingBuf *rb) {
    int thid = GetThreadId();

    for (;;) {
        int oldstat;
        int needWait;

        if (WaitSema(rb->sema) != 0) {
            return;
        }
        CpuSuspendIntr(&oldstat);
        needWait = !rb->aborted;
        if (pdiRingBufIsEof(rb)) {
            needWait = 0;
        }
        if (needWait) {
            rb->writeWaitThid = thid;
        }
        CpuResumeIntr(oldstat);
        if (SignalSema(rb->sema) != 0) {
            return;
        }
        if (!needWait) {
            return;
        }
        pdiSleepThread();
    }
}

void pdiRingBufAbortWrite(PdiRingBuf *rb) {
    if (rb->hasWriteJmp) {
        longjmp(rb->writeJmp, 1);
    }
}

void pdiRingBufAbortRead(PdiRingBuf *rb) {
    if (rb->hasReadJmp) {
        longjmp(rb->readJmp, 1);
    }
}

void pdiRingBufWaitWrite(PdiRingBuf *rb, int minFree) {
    if (!waitRingBuf(rb, minFree, 0, &rb->writeWaitThid)) {
        pdiRingBufAbortWrite(rb);
    }
}

void pdiRingBufWaitRead(PdiRingBuf *rb, int minUsed) {
    if (!waitRingBuf(rb, 0, minUsed, &rb->readWaitThid)) {
        pdiRingBufAbortRead(rb);
    }
}

void *pdiRingBufGetWritePtr(PdiRingBuf *rb) {
    return rb->buf + rb->writePos;
}

void *pdiRingBufGetReadPtr(PdiRingBuf *rb) {
    return rb->buf + rb->readPos;
}

int pdiRingBufGetWritableLinear(PdiRingBuf *rb) {
    int toEnd = rb->bufSize - rb->writePos;
    int freeSpace = rb->bufSize - rb->used;
    return freeSpace < toEnd ? freeSpace : toEnd;
}

int pdiRingBufGetReadableLinear(PdiRingBuf *rb) {
    int toEnd = rb->bufSize - rb->readPos;
    int used = rb->used;
    return used < toEnd ? used : toEnd;
}

void pdiRingBufCommitWrite(PdiRingBuf *rb, int size) {
    int bufSize;
    int used;
    int writePos;
    int freeSpace;

    WaitSema(rb->sema);
    bufSize = rb->bufSize;
    used = rb->used;
    writePos = rb->writePos;
    freeSpace = bufSize - used;
    if (freeSpace < size) {
        size = freeSpace;
    }
    writePos += size;
    if (writePos >= bufSize) {
        writePos -= bufSize;
    }
    rb->writePos = writePos;
    rb->used = used + size;
    wakeWaiter(&rb->readWaitThid);
    SignalSema(rb->sema);
}

void pdiRingBufCommitRead(PdiRingBuf *rb, int size) {
    int used;
    int readPos;
    int bufSize;

    WaitSema(rb->sema);
    used = rb->used;
    readPos = rb->readPos;
    bufSize = rb->bufSize;
    if (used < size) {
        size = used;
    }
    readPos += size;
    if (readPos >= bufSize) {
        readPos -= bufSize;
    }
    rb->readPos = readPos;
    rb->used = used - size;
    wakeWaiter(&rb->writeWaitThid);
    SignalSema(rb->sema);
}

void pdiRingBufWrite(PdiRingBuf *rb, int size, const void *src) {
    const unsigned char *p = (const unsigned char *)src;

    while (size > 0) {
        int chunk;

        pdiRingBufWaitWrite(rb, 1);
        chunk = pdiRingBufGetWritableLinear(rb);
        if (size < chunk) {
            chunk = size;
        }
        if (p != NULL) {
            pdiMemcpy(pdiRingBufGetWritePtr(rb), p, chunk);
            p += chunk;
        }
        pdiRingBufCommitWrite(rb, chunk);
        size -= chunk;
    }
}

void pdiRingBufRead(PdiRingBuf *rb, int size, void *dst) {
    unsigned char *p = (unsigned char *)dst;

    while (size > 0) {
        int chunk;

        pdiRingBufWaitRead(rb, 1);
        chunk = pdiRingBufGetReadableLinear(rb);
        if (size < chunk) {
            chunk = size;
        }
        if (p != NULL) {
            pdiMemcpy(p, pdiRingBufGetReadPtr(rb), chunk);
            p += chunk;
        }
        pdiRingBufCommitRead(rb, chunk);
        size -= chunk;
    }
}

int pdiRingBufGetU8Raw(PdiRingBuf *rb) {
    int val;

    pdiRingBufWaitRead(rb, 1);
    val = *(unsigned char *)pdiRingBufGetReadPtr(rb);
    pdiRingBufCommitRead(rb, 1);
    return val;
}

int pdiRingBufGetU8(PdiRingBuf *rb) {
    if (pdiRingBufIsEof(rb)) {
        pdiRingBufAbortRead(rb);
    }
    return pdiRingBufGetU8Raw(rb);
}

int pdiRingBufGetU16(PdiRingBuf *rb) {
    int lo = pdiRingBufGetU8(rb);
    int hi = pdiRingBufGetU8(rb);
    return (hi << 8) | lo;
}

unsigned int pdiRingBufGetU32(PdiRingBuf *rb) {
    unsigned int lo = pdiRingBufGetU16(rb);
    unsigned int hi = pdiRingBufGetU16(rb);
    return (hi << 16) | lo;
}

unsigned long long pdiRingBufGetU64(PdiRingBuf *rb) {
    unsigned long long lo = pdiRingBufGetU32(rb);
    unsigned long long hi = pdiRingBufGetU32(rb);
    return (hi << 32) | lo;
}

void pdiRingBufPutU8(PdiRingBuf *rb, int value) {
    pdiRingBufWaitWrite(rb, 1);
    *(unsigned char *)pdiRingBufGetWritePtr(rb) = value;
    pdiRingBufCommitWrite(rb, 1);
}

void pdiRingBufCopy(PdiRingBuf *dst, PdiRingBuf *src, int size) {
    while (size > 0) {
        int n0;
        int n1;
        int n;

        n0 = size;
        if (dst != NULL) {
            pdiRingBufWaitWrite(dst, 1);
            n0 = pdiRingBufGetWritableLinear(dst);
        }
        n1 = size;
        if (src != NULL) {
            pdiRingBufWaitRead(src, 1);
            n1 = pdiRingBufGetReadableLinear(src);
        }
        n = (n1 < n0) ? n1 : n0;
        n = (n < size) ? n : size;
        if (src != NULL && dst != NULL) {
            void *wptr = pdiRingBufGetWritePtr(dst);
            void *rptr = pdiRingBufGetReadPtr(src);
            pdiMemcpy(wptr, rptr, n);
        }
        if (dst != NULL) {
            pdiRingBufCommitWrite(dst, n);
        }
        if (src != NULL) {
            pdiRingBufCommitRead(src, n);
        }
        size -= n;
    }
}

int pdiRingBufIsEof(PdiRingBuf *rb) {
    if (rb->eof && rb->used == 0) {
        return 1;
    }
    return 0;
}
