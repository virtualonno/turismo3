#include "pdi/pdicdvd/pdicdvd_internal.h"

#define PDI_CDVD_RPC_ID 0x50434456
#define PDI_CDVD_CLOCK_RPC_ID 0x50636476

typedef struct CdvdReadArg {
    u_int lsn;
    int size;
    u_int eeAddr;
    int retry;
} CdvdReadArg;

typedef struct RpcServerContext {
    sceSifServeData sd;
    sceSifQueueData qd;
    int buf[4] __attribute__((aligned(16)));
} RpcServerContext;

typedef struct RpcAbortState {
    int sema;
    PdiRingBuf *ringBuf;
} RpcAbortState;

static u_int s_clockReply[16];
static RpcServerContext s_cdvdRpc;
static int s_readReply[16];
static RpcServerContext s_clockRpc;
static RpcAbortState s_rpcState;

static int s_version = 0x0105;

static inline void lockRpcState(void) {
    pdiWaitSema(s_rpcState.sema);
}

static void *cdvdRpcFunc(u_int fno, void *data, int size) {
    (void)size;
    switch (fno) {
    case 0:
        return &s_version;
    case 1:
        pdiCdvdClearDiscCheck();
        return NULL;
    case 2:
        pdiCdvdSetDiscCheck((const u_int *)data);
        return NULL;
    case 3: {
        const CdvdReadArg *arg = (const CdvdReadArg *)data;
        void *buf;
        PdiRingBuf rbObj;
        PdiCdvdStream streamObj;
        PdiSifStream dmaObj;
        PdiRingBuf *rb = &rbObj;
        PdiCdvdStream *stream = &streamObj;
        PdiSifStream *dma = &dmaObj;
        PdiCdvdRequest *lock;

        buf = pdiAllocMemory(0x20000);
        pdiRingBufInit(rb, buf, 0x20000);

        lockRpcState();
        {
            RpcAbortState *st = &s_rpcState;

            st->ringBuf = rb;
            pdiSignalSema(st->sema);

            pdiCdvdInitStream(stream);
            stream->ringBuf = rb;
            stream->priority = 1;
            stream->lsn = arg->lsn;
            stream->sectors = (arg->size + 2047) / 2048;
            stream->retry = (u_char)arg->retry;

            dma->ringBuf = rb;
            dma->eeAddr = arg->eeAddr;
            dma->size = arg->size;
            dma->chunkSize = 0x10000;

            lock = pdiCdvdAcquire(1);
            pdiStartJoinThread(&stream->thread, pdiCdvdReadStreamThread, 25, stream);
            pdiSifWriteFromRingBuf(dma);

            pdiWaitSema(st->sema);
            st->ringBuf = NULL;
            pdiSignalSema(st->sema);
        }

        pdiCdvdRelease(lock);
        pdiJoinThread(&stream->thread);
        pdiFreeMemory(buf);

        s_readReply[0] = (rb->aborted != 0);
        return s_readReply;
    }
    default:
        return NULL;
    }
}

void pdiCdvdRpcThread(void *arg) {
    RpcAbortState *st = &s_rpcState;
    RpcServerContext *ctx = &s_cdvdRpc;
    sceSifQueueData *qd;
    int tid;

    (void)arg;
    memset(st, 0, sizeof(RpcAbortState));
    st->sema = pdiCreateSema(1);
    tid = GetThreadId();
    qd = &ctx->qd;
    sceSifSetRpcQueue(qd, tid);
    sceSifRegisterRpc(&ctx->sd, PDI_CDVD_RPC_ID, cdvdRpcFunc, ctx->buf,
                      NULL, NULL, qd);
    sceSifRpcLoop(qd);
}

static void *clockRpcFunc(u_int fno, void *data, int size) {
    (void)data;
    (void)size;
    switch (fno) {
    case 0:
        return NULL;
    case 1:
        lockRpcState();
        {
            RpcAbortState *st = &s_rpcState;

            if (st->ringBuf != NULL) {
                pdiRingBufAbort(st->ringBuf);
                st->ringBuf = NULL;
            }
            pdiSignalSema(st->sema);
        }
        return NULL;
    case 2:
        pdiCdvdGetClock(s_clockReply);
        return s_clockReply;
    default:
        return NULL;
    }
}

void pdiCdvdClockRpcThread(void *arg) {
    RpcServerContext *ctx = &s_clockRpc;
    sceSifQueueData *qd;
    int tid;

    (void)arg;
    tid = GetThreadId();
    qd = &ctx->qd;
    sceSifSetRpcQueue(qd, tid);
    sceSifRegisterRpc(&ctx->sd, PDI_CDVD_CLOCK_RPC_ID, clockRpcFunc, ctx->buf,
                      NULL, NULL, qd);
    sceSifRpcLoop(qd);
}
