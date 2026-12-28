#include "pdi/pdispu2/pdispu2_internal.h"

static void setupVoice(int voice, u_int spuAddr, int pitch) {
    sceSdSetAddr(voice | SD_VA_SSA, spuAddr);
    sceSdSetParam(voice | SD_VP_ADSR1, 15);
    sceSdSetParam(voice | SD_VP_ADSR2, 0);
    sceSdSetParam(voice | SD_VP_PITCH, pitch);
}

static void startPlayback(PdiSpuAdpcmStream *s) {
    int oldstat;
    u_int addrL;
    u_int addrR;
    int offset;
#ifndef VERSION_JP
    int core = s->core;
    u_int voiceMask = s->voiceMask;
#endif

    CpuSuspendIntr(&oldstat);
    offset = ((signed char)s->bufIdx != 0) ? 1024 : 0;
    addrL = s->spuAddrL + offset;
    addrR = s->spuAddrR + offset;
    s->curBlock = s->bufIdx;
    setupVoice(s->voiceL, addrL, s->pitch);
    setupVoice(s->voiceR, addrR, s->pitch);
    pdiSpuVolCtrlSetGate(s->volCtrl, 0x8000);
    sceSdSetAddr(s->irqAddrKey, addrL + 512);
#ifndef VERSION_JP
    pdiSpuEnableIrq(core);
    CpuResumeIntr(oldstat);
    pdiSpuKeyOnCore(core, voiceMask);
#else
    pdiSpuEnableIrq(s->core);
    pdiSpuKeyOnCore(s->core, s->voiceMask);
    CpuResumeIntr(oldstat);
#endif
}

static void stopPlayback(PdiSpuAdpcmStream *s) {
    int v;

    s->curBlock = -1;
    sceSdSetAddr(s->irqAddrKey, s->spuAddrL + 2048);
    v = s->voiceL;
    sceSdSetParam(v | SD_VP_PITCH, 0);
    v = s->voiceR;
    sceSdSetParam(v | SD_VP_PITCH, 0);
    pdiSpuVolCtrlSetGate(s->volCtrl, 0);
    pdiSpuKeyOffCore(s->core, s->voiceMask);
}

static void patchAdpcmBlock(signed char *buf, int blockIdx) {
    signed char *p0 = &buf[1];
    signed char *p1 = &buf[1009];
    int b0 = *p0;
    int b1 = *p1;

    if (blockIdx == 0) {
        b0 |= 0x04;
        b1 &= ~0x01;
    } else {
        b0 &= ~0x04;
        b1 |= 0x01;
    }
    *p0 = b0;
    *p1 = b1;
}

static void transferAdpcmBlock(PdiSpuAdpcmStream *s, int blockIdx) {
    PdiSpuDmaReq reqBuf;
    PdiSpuDmaReq *req = &reqBuf;
    signed char *bufL = (signed char *)s->buf;
    signed char *bufR = bufL + 1024;
    int offset;

    patchAdpcmBlock(bufL, blockIdx);
    patchAdpcmBlock(bufR, blockIdx);
    offset = (blockIdx != 0) ? 1024 : 0;
    pdiSpuDmaReqInit(req);
    req->iopAddr = bufL;
    req->spuAddr = s->spuAddrL + offset;
    req->size = 1024;
    req->dir = 0;
    pdiSpuDmaSync(req);
    req->iopAddr = bufR;
    req->spuAddr = s->spuAddrR + offset;
    pdiSpuDmaSync(req);
    pdiDeleteSema(req->doneSema);
}

void pdiSpuAdpcmStreamInit(PdiSpuAdpcmStream *s) {
    memset(s, 0, sizeof(*s));
    s->core = 1;
    s->voice = 22;
    s->pitch = 4096;
    s->spuAddrL = 0x1d8000;
    s->spuAddrR = 0x1f8000;
}

static void adpcmIrqHandler(void *arg) {
    PdiSpuAdpcmStream *s = (PdiSpuAdpcmStream *)arg;
    int cur = s->curBlock;
    u_int base = s->spuAddrL;
    int next1 = cur + 1;
    int next = next1 & 3;
    int start;
    int end;
    int nax;
    int consume;
    int stop;

    if (cur < 0) {
        return;
    }
    start = base + (next << 9);
    end = base + ((next + 1) << 9);
    nax = pdiSpuGetAddrSafe(s->voiceL | SD_VA_NAX);
    if (nax < start || nax >= end) {
        return;
    }
    s->curBlock = next;
    sceSdSetAddr(s->irqAddrKey, s->spuAddrL + (((next + 1) & 3) << 9));
    consume = 1;
    stop = 0;
    if (next1 & 1) {
        consume = 0;
        if (!pdiDoubleBufTakeFullFlag(&s->doubleBuf)) {
            stop = 1;
            consume = 1;
        }
    }
    if (consume) {
        s->bufIdx ^= 2;
        pdiDoubleBufConsume(&s->doubleBuf, 0);
        if (pdiSpuClockTick(s->clock)) {
            s->stopped = 1;
            stop = 1;
        }
    }
    if (stop) {
        stopPlayback(s);
    }
}

static void adpcmVolCallback(void *arg, PdiSpuVolume *vol) {
    PdiSpuAdpcmStream *s = (PdiSpuAdpcmStream *)arg;
    int oldstat;

    CpuSuspendIntr(&oldstat);
    sceSdSetParam(s->voiceL | SD_VP_VOLL, (pdiSpuVolumeGetLeft(vol) >> 1) & 0x3fff);
    sceSdSetParam(s->voiceR | SD_VP_VOLR, (pdiSpuVolumeGetRight(vol) >> 1) & 0x3fff);
    CpuResumeIntr(oldstat);
}

void pdiSpuAdpcmStreamRun(PdiSpuAdpcmStream *s) {
    int oldstat;
    PdiRingBuf *rb = s->ringBuf;
    PdiSpuClock *clk = s->clock;
    PdiSpuVolCtrl *vc;
    u_int bit;
    int blockIdx;
    int needStart;
    int stopped;

    pdiDoubleBufInit(&s->doubleBuf);
    s->stopped = 1;
    s->irqAddrKey = s->core | SD_A_IRQA;
    s->voiceL = s->core | (s->voice << 1);
    s->voiceR = s->core | ((s->voice + 1) << 1);
    s->bufIdx = 0;
    bit = 1 << s->voice;
    s->voiceMask = bit | (bit << 1);
    pdiSpuAllocIrqCore(s->core);
    vc = s->volCtrl;
    vc->callback = adpcmVolCallback;
    vc->arg = s;
    stopPlayback(s);
    pdiSpuSetIrqHandler(s->core, adpcmIrqHandler, s);
    rb->hasReadJmp = 1;
    if (setjmp(rb->readJmp) == 0) {
        pdiSpuClockSetStep(clk, 1792, (s->pitch * 48000) / 4096);
        blockIdx = 0;
        while (!pdiRingBufIsEof(rb)) {
            pdiSpuClockCheckPause(clk);
            needStart = 0;
            pdiRingBufRead(rb, 2048, s->buf);
            transferAdpcmBlock(s, blockIdx);
            pdiDoubleBufProduce(&s->doubleBuf, 1);
            CpuSuspendIntr(&oldstat);
            stopped = s->stopped;
            s->stopped = 0;
            CpuResumeIntr(oldstat);
            if (stopped) {
                pdiSpuClockWaitStart(clk);
                needStart = 1;
            }
            if (pdiDoubleBufTakeEmptyFlag(&s->doubleBuf)) {
                needStart = 1;
            }
            if (needStart) {
                startPlayback(s);
            }
            blockIdx ^= 1;
        }
        pdiDoubleBufFlush(&s->doubleBuf);
    }
    pdiSpuSetIrqHandler(s->core, NULL, NULL);
    stopPlayback(s);
    {
        PdiSpuVolCtrl *vc2 = s->volCtrl;
        vc2->callback = NULL;
        vc2->arg = NULL;
    }
    pdiSpuFreeIrqCore(s->core);
    pdiDoubleBufWakeAll(&s->doubleBuf);
}

void pdiSpuAdpcmStreamThread(void *arg) {
    PdiSpuAdpcmStream *s = (PdiSpuAdpcmStream *)arg;

    pdiSpuAdpcmStreamRun(s);
    pdiExitJoinThread(&s->thread);
}
