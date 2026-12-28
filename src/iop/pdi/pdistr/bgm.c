#include "pdi/pdistr/pdistr_internal.h"

typedef struct BgmPlayCmd {
    int lsn;
    int sectors;
    int loop;
    int bufSize;
    char path[112];
} BgmPlayCmd;

typedef union BgmRpcBuf {
    BgmPlayCmd play;
    int volume;
    char raw[128];
} BgmRpcBuf;

typedef struct BgmCmdNode {
    struct BgmCmdNode *prev;
    struct BgmCmdNode *next;
    u_char queued;
    u_char started;
    u_char cmd;
} BgmCmdNode;

typedef struct BgmStatusReply {
    long long timeUsec;
    long long samplePos;
    int loopCount;
    int ended;
} BgmStatusReply;

typedef struct PdiBgmState {
    sceSifServeData serveData;
    sceSifQueueData queueData;
    BgmRpcBuf rpcBuf __attribute__((aligned(16)));
    int cmdSema;
    int lockSema;
    u_char playing;
    BgmPlayCmd pendingPlay;
    int pendingVolume;
    BgmPlayCmd activePlay;
    PdiSpuVolume volume;
    PdiSpuVolCtrl volCtrl;
    int srcType;
    void *workBuf;
    int sectors;
    u_char loop;
    PdiRingBuf srcRingBuf;
    PdiCdvdStream cdvdStream;
    PdiFileStream fileStream;
    PdiAudioStream audioStream;
    PdiJoinThread playThread;
    BgmCmdNode *cmdHead;
    BgmCmdNode *cmdTail;
    BgmCmdNode cmdNodes[5];
} PdiBgmState;

typedef struct AdsHeader {
    u_int magic;
    u_int headerSize;
    u_int format;
    u_int sampleRate;
    u_int channels;
    u_int interleave;
    u_int loopStart;
    u_int loopEnd;
} AdsHeader;

static PdiBgmState s_bgm;
static BgmStatusReply s_bgmStatus __attribute__((aligned(16)));

static void bgmDequeueCmd(BgmCmdNode *node);

void pdiAudioStreamInit(PdiAudioStream *s, PdiRingBuf *src, void *workBuf, int totalBytes) {
    PdiRingBuf *rb = &s->ringBuf;
    PdiSpuClock *clk;
    PdiSpuAdpcmStream *adpcm;
    PdiSpuPcmStream *pcm;

    s->srcRingBuf = src;
    s->format = -1;
    s->totalBytes = totalBytes;
    s->loopCount = 0;
    s->loop = 0;
    s->totalSamples = 0x7fffffffffffffffLL;
    pdiRingBufInit(rb, (char *)workBuf + 12288, 12288);

    clk = &s->clock;
    pdiSpuClockInit(clk);
    pdiSpuClockSetRange(clk, 0LL, 0x7fffffffffffffffLL);

    adpcm = &s->adpcm;
    pdiSpuAdpcmStreamInit(adpcm);
    adpcm->volCtrl = &s_bgm.volCtrl;
    adpcm->clock = clk;
    adpcm->ringBuf = rb;
    adpcm->buf = (unsigned char *)workBuf;

    pcm = &s->pcm;
    pdiSpuPcmStreamInit(pcm);
    pcm->volCtrl = &s_bgm.volCtrl;
    pcm->clock = clk;
    pcm->ringBuf = rb;
    pcm->buf = (unsigned char *)workBuf;
    pcm->bufSize = 12288;
}

void pdiAudioStreamRun(PdiAudioStream *s) {
    PdiRingBuf *src = s->srcRingBuf;

    src->hasReadJmp = 1;
    if (setjmp(src->readJmp) == 0) {
        AdsHeader hdr;
        u_int dataSize;
        PdiRingBuf *dst;
        int padBytes;

        hdr.magic = pdiRingBufGetU32(src);
        hdr.headerSize = pdiRingBufGetU32(src);
        hdr.format = pdiRingBufGetU32(src);
        hdr.sampleRate = pdiRingBufGetU32(src);
        hdr.channels = pdiRingBufGetU32(src);
        hdr.interleave = pdiRingBufGetU32(src);
        hdr.loopStart = pdiRingBufGetU32(src);
        hdr.loopEnd = pdiRingBufGetU32(src);
        (void)pdiRingBufGetU32(src);
        dataSize = pdiRingBufGetU32(src);

        dst = &s->ringBuf;
        switch (hdr.format) {
        case 16:
            s->format = 0;
            s->adpcm.pitch = (hdr.sampleRate << 12) / 48000U;
            s->totalSamples = (dataSize >> 5) * 28;
            if (s->loop != 0) {
                pdiSpuClockSetLoop(&s->clock, (int)s->totalSamples);
            }
            pdiStartJoinThread(&s->adpcm.thread, pdiSpuAdpcmStreamThread, 23, &s->adpcm);
            break;
        case 1:
            s->format = 1;
            s->totalSamples = dataSize >> 2;
            if (s->loop != 0) {
                pdiSpuClockSetLoop(&s->clock, (int)s->totalSamples);
            }
            pdiStartJoinThread(&s->pcm.thread, pdiSpuPcmStreamThread, 23, &s->pcm);
            break;
        default:
            dst = NULL;
            break;
        }

        padBytes = s->totalBytes;
        if (padBytes != 0) {
            padBytes = padBytes - dataSize - 40;
        }

        for (;;) {
            u_int rem = dataSize;
            while (rem != 0) {
                u_int chunk = (rem <= 6144) ? rem : 6144;
                pdiRingBufCopy(dst, src, chunk);
                rem -= chunk;
            }
            s->loopCount++;
            if (s->loop == 0) {
                break;
            }
            pdiRingBufRead(src, padBytes + 40, NULL);
        }

        pdiRingBufSetEof(&s->ringBuf);
    } else {
        pdiSpuClockStop(&s->clock);
        pdiRingBufAbort(&s->ringBuf);
    }
}

void pdiAudioStreamThread(void *arg) {
    PdiAudioStream *s = (PdiAudioStream *)arg;

    pdiAudioStreamRun(s);
    pdiExitJoinThread(&s->thread);
}

void pdiAudioStreamFinish(PdiAudioStream *s) {
    switch (s->format) {
    case 0:
        pdiJoinThread(&s->adpcm.thread);
        break;
    case 1:
        pdiJoinThread(&s->pcm.thread);
        break;
    }
    pdiSpuClockDestroy(&s->clock);
    pdiRingBufDestroy(&s->ringBuf);
}

static void bgmPlayThread(void *arg) {
    PdiBgmState *bgm = (PdiBgmState *)arg;

    pdiAudioStreamRun(&bgm->audioStream);
    pdiAudioStreamFinish(&bgm->audioStream);
    switch (bgm->srcType) {
    case 0:
        pdiJoinThread(&bgm->cdvdStream.thread);
        break;
    case 1:
        pdiJoinThread(&bgm->fileStream.thread);
        pdiFileClose(bgm->fileStream.file);
        break;
    }
    pdiRingBufDestroy(&bgm->srcRingBuf);
    pdiFreeMemory(bgm->workBuf);
    pdiExitJoinThread(&bgm->playThread);
}

static void bgmStopLocked(PdiBgmState *bgm) {
    if (bgm->playing != 0) {
        bgm->playing = 0;
        pdiRingBufAbort(&bgm->srcRingBuf);
        pdiSpuClockResume(&bgm->audioStream.clock);
        pdiJoinThread(&bgm->playThread);
    }
}

void pdiBgmPlay(int lsn, int sectors, int loop, int bufSize, const char *path) {
    PdiBgmState *bgm = &s_bgm;
    int allocSize;
    PdiAudioStream *as;

    pdiWaitSema(bgm->lockSema);
    bgmStopLocked(bgm);
    bufSize &= ~0x7ff;
    allocSize = bufSize + 24576;
    bgm->playing = 1;
    bgm->workBuf = pdiAllocMemory(allocSize);
    bgm->sectors = sectors;
    bgm->loop = loop;
    pdiRingBufInit(&bgm->srcRingBuf, (char *)bgm->workBuf + 24576, bufSize);

    if (path[0] == '\0') {
        PdiCdvdStream *cdvd = &bgm->cdvdStream;
        bgm->srcType = 0;
        pdiCdvdInitStream(cdvd);
        cdvd->ringBuf = &bgm->srcRingBuf;
        cdvd->priority = 2;
        cdvd->lsn = lsn;
        cdvd->sectors = sectors;
        cdvd->loop = loop;
        pdiStartJoinThread(&cdvd->thread, pdiCdvdReadStreamThread, 95, cdvd);
    } else {
        PdiFileStream *fs;
        bgm->srcType = 1;
        if (sectors == 0) {
            sectors = pdiGetFileSize(path);
        } else {
            sectors <<= 11;
        }
        fs = &bgm->fileStream;
        fs->file = pdiFileOpen(path, "r", 1);
        fs->ringBuf = &bgm->srcRingBuf;
        fs->offset = lsn;
        fs->size = sectors;
        fs->chunkSize = allocSize / 4;
        fs->loop = loop;
        pdiStartJoinThread(&fs->thread, pdiFileReadThread, 95, fs);
    }

    as = &bgm->audioStream;
    pdiAudioStreamInit(as, &bgm->srcRingBuf, bgm->workBuf, bgm->sectors << 11);
    as->loop = bgm->loop;
    pdiStartJoinThread(&bgm->playThread, bgmPlayThread, 23, bgm);
    pdiSignalSema(bgm->lockSema);
}

void pdiBgmStop(void) {
    PdiBgmState *bgm = &s_bgm;

    pdiWaitSema(bgm->lockSema);
    bgmStopLocked(bgm);
    pdiSignalSema(bgm->lockSema);
}

void pdiBgmSetVolume(int volume) {
    PdiBgmState *bgm = &s_bgm;

    pdiWaitSema(bgm->lockSema);
    pdiSpuVolCtrlSetMaster(&bgm->volCtrl, volume);
    pdiSignalSema(bgm->lockSema);
}

static void pdiBgmPause(void) {
    PdiBgmState *bgm = &s_bgm;

    pdiWaitSema(bgm->lockSema);
    pdiSpuClockPause(&bgm->audioStream.clock);
    pdiSignalSema(bgm->lockSema);
}

static void pdiBgmResume(void) {
    PdiBgmState *bgm = &s_bgm;

    pdiWaitSema(bgm->lockSema);
    pdiSpuClockResume(&bgm->audioStream.clock);
    pdiSignalSema(bgm->lockSema);
}

static void bgmEnqueueCmd(int cmd) {
    int oldstat;
    PdiBgmState *bgm;
    BgmCmdNode *node;
    BgmCmdNode *tail;

    CpuSuspendIntr(&oldstat);
    bgm = &s_bgm;
    node = &bgm->cmdNodes[cmd];
    bgmDequeueCmd(node);
    tail = bgm->cmdTail;
    *(tail != NULL ? &tail->next : &bgm->cmdHead) = node;
    bgm->cmdTail = node;
    node->prev = tail;
    node->next = NULL;
    node->queued = 1;
    node->started = 0;
    node->cmd = cmd;
    CpuResumeIntr(oldstat);
    pdiSignalSema(bgm->cmdSema);
}

static void bgmDequeueCmd(BgmCmdNode *node) {
    int oldstat;

    CpuSuspendIntr(&oldstat);
    if (node->queued != 0) {
        PdiBgmState *bgm = &s_bgm;
        BgmCmdNode *prev = node->prev;
        BgmCmdNode *next = node->next;
        BgmCmdNode **nextPtr = &prev->next;
        BgmCmdNode **prevPtr = &next->prev;
        if (prev == NULL) {
            nextPtr = &bgm->cmdHead;
        }
        *nextPtr = next;
        if (next == NULL) {
            prevPtr = &bgm->cmdTail;
        }
        *prevPtr = prev;
        node->prev = NULL;
        node->next = NULL;
        node->queued = 0;
    }
    CpuResumeIntr(oldstat);
}

static void bgmWorkerThread(void *arg) {
    PdiBgmState *bgm = (PdiBgmState *)arg;

    for (;;) {
        pdiWaitSema(bgm->cmdSema);
        for (;;) {
            int oldstat;
            BgmCmdNode *node;
            int vol;
            int cmd;

            CpuSuspendIntr(&oldstat);
            bgm->activePlay = bgm->pendingPlay;
            vol = bgm->pendingVolume;
            node = bgm->cmdHead;
            if (node != NULL) {
                bgmDequeueCmd(node);
                cmd = (signed char)node->cmd;
            } else {
                cmd = 5;
            }
            CpuResumeIntr(oldstat);

            if (node == NULL) {
                break;
            }

            switch (cmd) {
            case 0:
                pdiBgmSetVolume(vol);
                break;
            case 1:
                pdiBgmPlay(bgm->activePlay.lsn, bgm->activePlay.sectors,
                           bgm->activePlay.loop, bgm->activePlay.bufSize,
                           bgm->activePlay.path);
                bgm->cmdNodes[1].started = 1;
                break;
            case 2:
                pdiBgmPause();
                break;
            case 3:
                pdiBgmResume();
                break;
            case 4:
                pdiBgmStop();
                break;
            }
        }
    }
}

static void *bgmRpcHandler(u_int fno, void *data, int size) {
    PdiBgmState *bgm = &s_bgm;
    BgmRpcBuf *buf = (BgmRpcBuf *)data;
    int oldstat;

    switch (fno) {
    case 1:
        CpuSuspendIntr(&oldstat);
        bgm->pendingPlay = buf->play;
        bgmEnqueueCmd(1);
        CpuResumeIntr(oldstat);
        break;
    case 2:
        bgmEnqueueCmd(4);
        break;
    case 3:
        CpuSuspendIntr(&oldstat);
        bgm->pendingVolume = buf->volume;
        bgmEnqueueCmd(0);
        CpuResumeIntr(oldstat);
        break;
    case 4:
        bgmEnqueueCmd(2);
        break;
    case 5:
        bgmEnqueueCmd(3);
        break;
    case 6:
        CpuSuspendIntr(&oldstat);
        s_bgmStatus.timeUsec = 0;
        s_bgmStatus.samplePos = 0;
        s_bgmStatus.loopCount = 0;
        s_bgmStatus.ended = 0;
        if (bgm->cmdNodes[1].started != 0) {
            PdiAudioStream *as = &bgm->audioStream;
            s_bgmStatus.timeUsec = as->clock.curUsec;
            s_bgmStatus.samplePos = as->clock.curSamples;
            s_bgmStatus.loopCount = as->clock.loopCount;
            s_bgmStatus.ended = ((long long)as->clock.curSamples >= as->totalSamples);
        }
        CpuResumeIntr(oldstat);
        return &s_bgmStatus;
    }
    return NULL;
}

void pdiBgmRpcThread(void *arg) {
    PdiBgmState *bgm = &s_bgm;
    PdiSpuVolCtrl *vc;

    memset(bgm, 0, sizeof(PdiBgmState));
    bgm->cmdSema = pdiCreateSema(0);
    bgm->lockSema = pdiCreateSema(1);
    pdiSpuVolumeInit(&bgm->volume);
    vc = &bgm->volCtrl;
    vc->vol = &bgm->volume;
    vc->callback = NULL;
    vc->arg = NULL;
    pdiCreateAndStartThreadSimple(bgmWorkerThread, 75, bgm);
    sceSifSetRpcQueue(&bgm->queueData, GetThreadId());
    sceSifRegisterRpc(&bgm->serveData, 0x5042474d, bgmRpcHandler, &bgm->rpcBuf,
                      NULL, NULL, &bgm->queueData);
    sceSifRpcLoop(&bgm->queueData);
}
