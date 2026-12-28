#include "pdi/pdistr/pdistr_internal.h"

typedef struct MpegOpenArgs {
    u_int flags;
    int lsn;
    int sectors;
    char path[116];
} MpegOpenArgs;

typedef struct MpegReadArgs {
    u_int eeAddr;
    int size;
} MpegReadArgs;

#ifdef VERSION_JP
typedef struct MpegRpcBuf {
    MpegOpenArgs open;
    MpegReadArgs read;
    long long audio;
} MpegRpcBuf;
#else
typedef struct MpegAudioRangeArgs {
    long long startTime;
    long long endTime;
} MpegAudioRangeArgs;

typedef union MpegRpcBuf {
    MpegOpenArgs open;
    MpegReadArgs read;
    MpegAudioRangeArgs audio;
    char raw[128];
} MpegRpcBuf;
#endif

typedef struct MpegCdvdSrc {
    PdiCdvdStream stream;
    PdiRingBuf ringBuf;
    void *buf;
} MpegCdvdSrc;

typedef struct MpegFileSrc {
    PdiFileStream stream;
    PdiRingBuf ringBuf;
    void *buf;
} MpegFileSrc;

typedef struct PdiMpegState {
#ifdef VERSION_JP
    sceSifServeData serveData;
    sceSifQueueData queueData;
    MpegRpcBuf rpcBuf __attribute__((aligned(16)));
#else
    sceSifServeData serveData[2];
    sceSifQueueData queueData[2];
    MpegRpcBuf rpcBuf[2] __attribute__((aligned(16)));
#endif
    int unusedSema;
    int lockSema;
    u_char active;
    PdiJoinThread demuxThread;
    u_char noAudio;
    u_char loop;
    int sectors;
    PdiRingBuf *srcRingBuf;
    int srcType;
    MpegCdvdSrc cdvd;
    MpegFileSrc file;
#ifndef VERSION_JP
    PdiAudioStream audioStream;
#endif
    PdiRingBuf audioRingBuf;
    void *audioBuf;
    PdiRingBuf videoRingBuf;
    void *videoBuf;
} PdiMpegState;

static PdiMpegState s_mpeg;

static void mpegInitVideoBuf(PdiMpegState *m) {
    void *buf = pdiAllocMemory(0x8000);
    m->videoBuf = buf;
    pdiRingBufInit(&m->videoRingBuf, buf, 0x8000);
}

#ifndef VERSION_JP
static void mpegInitAudioStream(PdiMpegState *m) {
    if (m->noAudio == 0) {
        void *buf = pdiAllocMemory(0xa000);
        m->audioBuf = buf;
        pdiRingBufInit(&m->audioRingBuf, (char *)buf + 24576, 16384);
        pdiAudioStreamInit(&m->audioStream, &m->audioRingBuf, m->audioBuf, 0);
        pdiSpuClockSetRange(&m->audioStream.clock, -1LL, -1LL);
    }
}
#endif

static void mpegRunDemux(PdiMpegState *m) {
    PdiRingBuf *audioRb = NULL;
#ifdef VERSION_JP
    MpegAudioCtx audioCtx;
#endif

    if (m->noAudio == 0) {
#ifdef VERSION_JP
        void *buf = pdiAllocMemory(0xa000);
        m->audioBuf = buf;
        pdiRingBufInit(&m->audioRingBuf, (char *)buf + 24576, 16384);
        audioCtx.srcRingBuf = &m->audioRingBuf;
        audioCtx.workBuf = m->audioBuf;
        pdiStartJoinThread(&audioCtx.thread, pdiMpegAudioThread, 23, &audioCtx);
#else
        pdiStartJoinThread(&m->audioStream.thread, pdiAudioStreamThread, 23, &m->audioStream);
#endif
        audioRb = &m->audioRingBuf;
    }

    pdiMpegDemux(&m->videoRingBuf, audioRb, m->srcRingBuf, m->loop, m->sectors);

    if (m->noAudio == 0) {
#ifdef VERSION_JP
        pdiJoinThread(&audioCtx.thread);
#else
        PdiAudioStream *as = &m->audioStream;
        pdiJoinThread(&as->thread);
        pdiAudioStreamFinish(as);
#endif
        pdiRingBufDestroy(&m->audioRingBuf);
        pdiFreeMemory(m->audioBuf);
    }

    pdiRingBufWaitEof(&m->videoRingBuf);
    pdiRingBufDestroy(&m->videoRingBuf);
    pdiFreeMemory(m->videoBuf);
}

static void mpegDemuxThread(void *arg) {
    PdiMpegState *m = (PdiMpegState *)arg;

    mpegRunDemux(m);
#ifdef VERSION_JP
    switch (m->srcType) {
    case 0:
        pdiJoinThread(&m->cdvd.stream.thread);
        pdiRingBufDestroy(&m->cdvd.ringBuf);
        pdiFreeMemory(m->cdvd.buf);
        break;
    case 1:
        pdiJoinThread(&m->file.stream.thread);
        pdiFileClose(m->file.stream.file);
        pdiRingBufDestroy(&m->file.ringBuf);
        pdiFreeMemory(m->file.buf);
        break;
    }
#else
    if (m->srcType != 1) {
        if (m->srcType == 0) {
            pdiJoinThread(&m->cdvd.stream.thread);
            pdiRingBufDestroy(&m->cdvd.ringBuf);
            pdiFreeMemory(m->cdvd.buf);
        }
    } else {
        pdiJoinThread(&m->file.stream.thread);
        pdiFileClose(m->file.stream.file);
        pdiRingBufDestroy(&m->file.ringBuf);
        pdiFreeMemory(m->file.buf);
    }
#endif
    pdiExitJoinThread(&m->demuxThread);
}

static void mpegStopLocked(PdiMpegState *m) {
    if (m->active != 0) {
        m->active = 0;
        pdiRingBufAbort(m->srcRingBuf);
        if (m->noAudio == 0) {
            pdiRingBufAbort(&m->audioRingBuf);
        }
        pdiRingBufAbort(&m->videoRingBuf);
        pdiJoinThread(&m->demuxThread);
    }
}

int pdiGetFileSize(const char *path) {
    PdiFile *f = pdiFileOpen(path, "r", 1);
    int size = pdiFileSeek(f, 0, SCE_SEEK_END);
    pdiFileClose(f);
    return size;
}

static void mpegOpen(u_int flags, int lsn, int sectors, const char *path) {
    PdiMpegState *m = &s_mpeg;

    pdiWaitSema(m->lockSema);
    mpegStopLocked(m);
    m->active = 1;
    m->noAudio = flags & 1;
    m->loop = (flags >> 1) & 1;
    m->sectors = sectors;

    if (path[0] == '\0') {
        void *buf;
        PdiCdvdStream *cdvd;
        m->srcType = 0;
        buf = pdiAllocMemory(0x40000);
        m->cdvd.buf = buf;
        pdiRingBufInit(&m->cdvd.ringBuf, buf, 0x40000);
        m->srcRingBuf = &m->cdvd.ringBuf;
        cdvd = &m->cdvd.stream;
        pdiCdvdInitStream(cdvd);
        cdvd->ringBuf = &m->cdvd.ringBuf;
        cdvd->priority = 2;
        cdvd->lsn = lsn;
        cdvd->sectors = sectors;
        cdvd->loop = m->loop;
        pdiStartJoinThread(&cdvd->thread, pdiCdvdReadStreamThread, 95, cdvd);
    } else {
        void *buf;
        PdiFileStream *fs;
        m->srcType = 1;
        buf = pdiAllocMemory(0x40000);
        m->file.buf = buf;
        pdiRingBufInit(&m->file.ringBuf, buf, 0x40000);
        m->srcRingBuf = &m->file.ringBuf;
        if (sectors == 0) {
            sectors = pdiGetFileSize(path);
        } else {
            sectors <<= 11;
        }
        fs = &m->file.stream;
        fs->file = pdiFileOpen(path, "r", 1);
        fs->ringBuf = &m->file.ringBuf;
        fs->offset = lsn;
        fs->size = sectors;
        fs->chunkSize = 0x10000;
        fs->loop = m->loop;
        pdiStartJoinThread(&fs->thread, pdiFileReadThread, 95, fs);
    }

    mpegInitVideoBuf(m);
#ifndef VERSION_JP
    mpegInitAudioStream(m);
#endif
    pdiStartJoinThread(&m->demuxThread, mpegDemuxThread, 108, m);
    pdiSignalSema(m->lockSema);
}

#ifdef VERSION_JP
void pdiMpegOpenRingBuf(int noAudio, PdiRingBuf *srcRingBuf) {
    PdiMpegState *m = &s_mpeg;

    pdiWaitSema(m->lockSema);
    mpegStopLocked(m);
    m->active = 1;
    m->noAudio = noAudio;
    m->srcRingBuf = srcRingBuf;
    mpegInitVideoBuf(m);
    pdiStartJoinThread(&m->demuxThread, mpegDemuxThread, 108, m);
    pdiSignalSema(m->lockSema);
}
#endif

static void *mpegRead(u_int eeAddr, int size) {
    PdiSifStream s;
    s.ringBuf = &s_mpeg.videoRingBuf;
    s.eeAddr = eeAddr;
    s.size = size;
    s.chunkSize = 4096;
    pdiSifWriteFromRingBuf(&s);
    return NULL;
}

#ifndef VERSION_JP
static void mpegSetAudioRange(long long startTime, long long endTime) {
    PdiMpegState *m = &s_mpeg;

    pdiWaitSema(m->lockSema);
    if (m->active != 0 && m->noAudio == 0) {
        pdiSpuClockSetRange(&m->audioStream.clock, startTime, endTime);
    }
    pdiSignalSema(m->lockSema);
}
#endif

void pdiMpegClose(void) {
    PdiMpegState *m = &s_mpeg;

    pdiWaitSema(m->lockSema);
    mpegStopLocked(m);
    pdiSignalSema(m->lockSema);
}

static void *mpegRpcHandler(u_int fno, void *data, int size) {
    MpegRpcBuf *buf = (MpegRpcBuf *)data;

    switch (fno) {
    case 1:
        mpegOpen(buf->open.flags, buf->open.lsn, buf->open.sectors, buf->open.path);
        break;
    case 2:
        return mpegRead(buf->read.eeAddr, buf->read.size);
    case 3:
#ifndef VERSION_JP
        mpegSetAudioRange(buf->audio.startTime, buf->audio.endTime);
#endif
        break;
    case 4:
        pdiMpegClose();
        break;
    }
    return NULL;
}

#ifdef VERSION_JP
void pdiMpegRpcThread(void *arg) {
    PdiMpegState *m = &s_mpeg;

    m->unusedSema = pdiCreateSema(0);
    m->lockSema = pdiCreateSema(1);
    m->active = 0;
    sceSifSetRpcQueue(&m->queueData, GetThreadId());
    sceSifRegisterRpc(&m->serveData, 0x4d504547, mpegRpcHandler, &m->rpcBuf,
                      NULL, NULL, &m->queueData);
    sceSifRpcLoop(&m->queueData);
}
#else
void pdiMpegInit(void) {
    PdiMpegState *m = &s_mpeg;

    m->unusedSema = pdiCreateSema(0);
    m->lockSema = pdiCreateSema(1);
    m->active = 0;
}

void pdiMpegRpcThread(void *arg) {
    int idx = (int)arg;
    PdiMpegState *m = &s_mpeg;

    sceSifSetRpcQueue(&m->queueData[idx], GetThreadId());
    sceSifRegisterRpc(&m->serveData[idx], (idx == 0) ? 0x4d504731 : 0x4d504732,
                      mpegRpcHandler, (idx == 0) ? &m->rpcBuf[0] : &m->rpcBuf[1],
                      NULL, NULL, &m->queueData[idx]);
    sceSifRpcLoop(&m->queueData[idx]);
}
#endif
