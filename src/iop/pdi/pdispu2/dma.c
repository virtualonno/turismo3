#include "pdi/pdispu2/pdispu2_internal.h"

typedef struct PdiSpuDmaQueue {
    int waitSema;
    int mutexSema;
    PdiSpuDmaReq *head;
    PdiSpuDmaReq *tail;
} PdiSpuDmaQueue;

typedef struct RingBufOps {
    void (*wait)(PdiRingBuf *rb, int size);
    int (*getLinear)(PdiRingBuf *rb);
    void (*commit)(PdiRingBuf *rb, int size);
    void *(*getPtr)(PdiRingBuf *rb);
} RingBufOps;

static PdiSpuDmaQueue s_dmaQueue;

static RingBufOps s_ringReadOps = {
    pdiRingBufWaitRead,
    pdiRingBufGetReadableLinear,
    pdiRingBufCommitRead,
    pdiRingBufGetReadPtr
};

static RingBufOps s_ringWriteOps = {
    pdiRingBufWaitWrite,
    pdiRingBufGetWritableLinear,
    pdiRingBufCommitWrite,
    pdiRingBufGetWritePtr
};

void pdiSpuDmaReqInit(PdiSpuDmaReq *req) {
    memset(req, 0, sizeof(*req));
    req->doneSema = pdiCreateSema(0);
}

void pdiSpuDmaEnqueue(PdiSpuDmaReq *req) {
    PdiSpuDmaQueue *q = &s_dmaQueue;
    PdiSpuDmaReq *tail;

    pdiWaitSema(q->mutexSema);
    tail = q->tail;
    if (tail == NULL) {
        q->head = req;
    } else {
        tail->next = req;
    }
    req->prev = tail;
    req->next = NULL;
    q->tail = req;
    pdiSignalSema(q->mutexSema);
    pdiSignalSema(q->waitSema);
}

static void dmaDequeue(PdiSpuDmaReq *req) {
    PdiSpuDmaQueue *q = &s_dmaQueue;
    PdiSpuDmaReq *prev;
    PdiSpuDmaReq *next;

    pdiWaitSema(q->mutexSema);
    prev = req->prev;
    next = req->next;
    if (prev == NULL) {
        q->head = next;
    } else {
        prev->next = next;
    }
    if (next == NULL) {
        q->tail = prev;
    } else {
        next->prev = prev;
    }
    pdiSignalSema(q->mutexSema);
}

void pdiSpuDmaSync(PdiSpuDmaReq *req) {
    pdiSpuDmaEnqueue(req);
    pdiWaitSema(req->doneSema);
}

void pdiSpuInitDmaQueue(void) {
    memset(&s_dmaQueue, 0, sizeof(s_dmaQueue));
    s_dmaQueue.waitSema = pdiCreateSema(0);
    s_dmaQueue.mutexSema = pdiCreateSema(1);
}

static int dmaIntrHandler(int ch, void *arg) {
    pdiSpuSetTransIntrHandler(ch, NULL, NULL);
    pdiSignalSema((int)arg);
    return 0;
}

void pdiSpuDmaThread(void *arg) {
    PdiSpuDmaQueue *q = &s_dmaQueue;
    int doneSema;
    int oldstat;

    (void)arg;
    doneSema = pdiCreateSema(0);
    for (;;) {
        PdiSpuDmaReq *req;

        pdiWaitSema(q->waitSema);
        while ((req = q->head) != NULL) {
            int ch = pdiSpuAllocDmaChannel(-1);
            int mode = (req->dir != 0) ? SD_TRANS_MODE_READ : SD_TRANS_MODE_WRITE;
            int ret;

            pdiSpuSetTransIntrHandler(ch, dmaIntrHandler, (void *)doneSema);
            for (;;) {
                CpuSuspendIntr(&oldstat);
                ret = sceSdVoiceTrans(ch, mode, (u_char *)req->iopAddr,
                                      req->spuAddr, req->size);
                CpuResumeIntr(oldstat);
                if (ret >= (int)req->size) {
                    break;
                }
                DelayThread(1000);
            }
            pdiWaitSema(doneSema);
            pdiSpuFreeDmaChannel(ch);
            dmaDequeue(req);
            pdiSignalSema(req->doneSema);
        }
    }
}

static void spuRingTransferLoop(PdiSpuRingStream *s, PdiSpuDmaReq *req,
                                RingBufOps *ops) {
    u_int spuAddr = s->spuAddr;
    int remain = s->size;
    PdiRingBuf *rb = s->ringBuf;

    while (remain != 0) {
        int block = s->chunkSize;
        int left;
        u_int addr;

        if (remain < block) {
            block = remain;
        }
        ops->wait(rb, block);
        addr = spuAddr;
        left = block;
        while (left != 0) {
            int linear = ops->getLinear(rb);
            if (left < linear) {
                linear = left;
            }
            req->iopAddr = ops->getPtr(rb);
            req->spuAddr = addr;
            req->size = linear;
            req->dir = s->dir;
            pdiSpuDmaSync(req);
            ops->commit(rb, linear);
            addr += linear;
            left -= linear;
        }
        remain -= block;
        spuAddr += block;
    }
}

void pdiSpuRingStreamRun(PdiSpuRingStream *s) {
    PdiSpuDmaReq reqBuf;
    PdiSpuDmaReq *req = &reqBuf;
    PdiRingBuf *rb = s->ringBuf;

    pdiSpuDmaReqInit(req);
    if (s->dir == 0) {
        rb->hasReadJmp = 1;
        if (setjmp(rb->readJmp) == 0) {
            spuRingTransferLoop(s, req, &s_ringReadOps);
        }
    } else {
        rb->hasWriteJmp = 1;
        if (setjmp(rb->writeJmp) == 0) {
            spuRingTransferLoop(s, req, &s_ringWriteOps);
        }
    }
    pdiDeleteSema(req->doneSema);
}

void pdiSpuRingStreamThread(void *arg) {
    PdiSpuRingStream *s = (PdiSpuRingStream *)arg;

    pdiSpuRingStreamRun(s);
    pdiExitJoinThread(&s->thread);
}
