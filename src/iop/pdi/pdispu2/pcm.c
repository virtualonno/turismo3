#include "pdi/pdispu2/pdispu2_internal.h"

typedef struct RpcDmaArgs {
    u_int spuAddr;
    u_int eeAddr;
    int size;
} RpcDmaArgs;

typedef struct RpcServer {
    sceSifServeData sdata;
    sceSifQueueData qdata;
    u_char buf[848] __attribute__((aligned(16)));
} RpcServer;

static int s_rpcVersion = 0x0109;
static u_int s_rpcIds[2] = { 0x53505550, 0x53505556 };
static RpcServer s_rpcServers[2];

static void startBlockTrans(PdiSpuPcmStream *s, u_char *buf, int size) {
    int oldstat;

    CpuSuspendIntr(&oldstat);
    sceSdBlockTrans(s->dmaCh, SD_TRANS_MODE_WRITE | SD_BLOCK_LOOP, buf, size);
    CpuResumeIntr(oldstat);
    pdiSpuVolCtrlSetGate(s->volCtrl, 0x8000);
}

static void stopBlockTrans(PdiSpuPcmStream *s) {
    int oldstat;

    pdiSpuVolCtrlSetGate(s->volCtrl, 0);
    CpuSuspendIntr(&oldstat);
    sceSdBlockTrans(s->dmaCh, SD_TRANS_MODE_STOP, NULL, 0);
    CpuResumeIntr(oldstat);
}

static int pcmTransCallback(int ch, void *arg) {
    PdiSpuPcmStream *s = (PdiSpuPcmStream *)arg;
    int stop;

    (void)ch;
    stop = pdiDoubleBufConsume(&s->doubleBuf, 0) != 0;
    if (pdiSpuClockTick(s->clock)) {
        s->stopped = 1;
        stop = 1;
    }
    if (stop) {
        stopBlockTrans(s);
    }
    return 0;
}

void pdiSpuPcmStreamInit(PdiSpuPcmStream *s) {
    memset(s, 0, sizeof(*s));
    s->dmaCh = 3;
}

static void pcmVolCallback(void *arg, PdiSpuVolume *vol) {
    PdiSpuPcmStream *s = (PdiSpuPcmStream *)arg;
    int oldstat;

    CpuSuspendIntr(&oldstat);
    sceSdSetParam(s->dmaCh | SD_P_BVOLL, pdiSpuVolumeGetLeft(vol));
    sceSdSetParam(s->dmaCh | SD_P_BVOLR, pdiSpuVolumeGetRight(vol));
    CpuResumeIntr(oldstat);
}

void pdiSpuPcmStreamRun(PdiSpuPcmStream *s) {
    int oldstat;
    PdiRingBuf *rb = s->ringBuf;
    PdiSpuClock *clk = s->clock;
    int halfIdx;
    int halfSize;
    u_char *buf0;
    u_char *buf1;

    pdiDoubleBufInit(&s->doubleBuf);
    s->stopped = 1;
    s->dmaCh = pdiSpuAllocDmaChannel(s->dmaCh);
    {
        PdiSpuVolCtrl *vc = s->volCtrl;
        vc->callback = pcmVolCallback;
        vc->arg = s;
    }
    stopBlockTrans(s);
    pdiSpuSetTransIntrHandler(s->dmaCh, pcmTransCallback, s);
    rb->hasReadJmp = 1;
    if (setjmp(rb->readJmp) == 0) {
        halfIdx = 0;
        halfSize = (s->bufSize >> 1) & ~2047;
        buf0 = s->buf;
        buf1 = buf0 + halfSize;
        pdiSpuClockSetStep(clk, (halfSize / 2048) * 512, 48000);
        while (!pdiRingBufIsEof(rb)) {
            int avail;
            int pad;
            u_char *dst;
            int stopped;
            int needStart;

            pdiSpuClockCheckPause(clk);
            pdiRingBufWaitRead(rb, halfSize);
            avail = rb->used;
            avail = (avail < halfSize) ? avail : halfSize;
            dst = (halfIdx == 0) ? buf0 : buf1;
            pdiRingBufRead(rb, avail, dst);
            pad = halfSize - avail;
            if (pad != 0) {
                memset(dst + avail, 0, pad);
            }
            pdiDoubleBufProduce(&s->doubleBuf, 1);
            CpuSuspendIntr(&oldstat);
            stopped = s->stopped;
            s->stopped = 0;
            CpuResumeIntr(oldstat);
            needStart = 0;
            if (stopped) {
                pdiSpuClockWaitStart(clk);
                needStart = 1;
            }
            if (pdiDoubleBufTakeEmptyFlag(&s->doubleBuf)) {
                needStart = 1;
            }
            if (needStart) {
                if (halfIdx != 0) {
                    pdiMemcpy(buf0, buf1, halfSize);
                }
                startBlockTrans(s, buf0, halfSize * 2);
                halfIdx = 0;
            }
            halfIdx ^= 1;
        }
        pdiDoubleBufFlush(&s->doubleBuf);
    }
    pdiSpuSetTransIntrHandler(s->dmaCh, NULL, NULL);
    stopBlockTrans(s);
    {
        PdiSpuVolCtrl *vc = s->volCtrl;
        vc->callback = NULL;
        vc->arg = NULL;
    }
    pdiSpuFreeDmaChannel(s->dmaCh);
    pdiDoubleBufWakeAll(&s->doubleBuf);
}

void pdiSpuPcmStreamThread(void *arg) {
    PdiSpuPcmStream *s = (PdiSpuPcmStream *)arg;

    pdiSpuPcmStreamRun(s);
    pdiExitJoinThread(&s->thread);
}

void pdiSpuInitRpc(void) {
}

static void rpcTransferSpu(RpcDmaArgs *args, int dir) {
    PdiSifStream sifBuf;
    PdiSpuRingStream spuBuf;
    PdiRingBuf rbBuf;
    PdiSifStream *sif = &sifBuf;
    PdiSpuRingStream *spu = &spuBuf;
    PdiRingBuf *rb = &rbBuf;
    void *buf;

    buf = pdiAllocMemory(0x20000);
    pdiRingBufInit(rb, buf, 0x20000);
    spu->ringBuf = rb;
    spu->spuAddr = args->spuAddr;
    spu->size = args->size;
    spu->chunkSize = 0x8000;
    spu->dir = dir;
    sif->ringBuf = rb;
    sif->eeAddr = args->eeAddr;
    sif->size = args->size;
    sif->chunkSize = 0x8000;
    pdiStartJoinThread(&spu->thread, pdiSpuRingStreamThread, 23, spu);
    (!dir ? pdiSifReadToRingBuf : pdiSifWriteFromRingBuf)(sif);
    pdiJoinThread(&spu->thread);
    pdiRingBufDestroy(rb);
    pdiFreeMemory(buf);
}

static void *rpcHandler(u_int cmd, void *data, int size) {
    (void)size;
    switch (cmd) {
    case 0:
        return &s_rpcVersion;
    case 1:
        rpcTransferSpu((RpcDmaArgs *)data, 1);
        return NULL;
    case 2:
        rpcTransferSpu((RpcDmaArgs *)data, 0);
        return NULL;
    case 3:
        return pdiSpuQueryVoiceStatus();
    case 4:
        return pdiSpuApplySpuState((SpuState *)data);
    case 5: {
        int *p = (int *)data;
        pdiSpuSetSpdifOut(p[0]);
        pdiSpuSetSpdifCopyProtect(p[1]);
        pdiSpuSetSpdifMedia(p[2]);
        pdiSpuApplySpdifMode();
        break;
    }
    }
    return NULL;
}

void pdiSpuRpcThread(void *arg) {
    int idx = (int)arg;
    RpcServer *srv = &s_rpcServers[idx];

    sceSifSetRpcQueue(&srv->qdata, GetThreadId());
    sceSifRegisterRpc(&srv->sdata, s_rpcIds[idx], rpcHandler, srv->buf,
                      NULL, NULL, &srv->qdata);
    sceSifRpcLoop(&srv->qdata);
}
