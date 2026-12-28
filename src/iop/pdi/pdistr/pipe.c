#include "pdi/pdistr/pdistr_internal.h"

typedef struct PipeOpenArgs {
    int offset;
    int size;
    u_int bufSize;
    int reserved[2];
    char path[108];
} PipeOpenArgs;

typedef struct PipeRwArgs {
    PdiRingBuf *handle;
    u_int addr;
    int size;
} PipeRwArgs;

typedef union PipeRpcBuf {
    PipeOpenArgs open;
    PipeRwArgs rw;
    char path[128];
    void *handle;
} PipeRpcBuf;

typedef struct PdiPipeHandle {
    PdiRingBuf ringBuf;
    void *buf;
    int type;
    PdiCdvdRequest *cdvdReq;
    PdiCdvdStream cdvdStream;
    PdiFileStream fileStream;
} PdiPipeHandle;

typedef struct PdiPipeState {
    sceSifServeData serveData;
    sceSifQueueData queueData;
    PipeRpcBuf rpcBuf __attribute__((aligned(16)));
    int replyBuf[16] __attribute__((aligned(16)));
} PdiPipeState;

static int s_pipeVersion __attribute__((aligned(16))) = PDISTR_VERSION;
static PdiPipeState s_pipe;

static PdiPipeHandle *pipeCreate(PipeOpenArgs *args, int isWrite) {
    u_int bufSize = args->bufSize;
    PdiPipeHandle *h = (PdiPipeHandle *)pdiAllocMemoryLast(sizeof(PdiPipeHandle));
    void *buf = pdiAllocMemoryRange(8192, 8192, bufSize, &bufSize);

    h->buf = buf;
    pdiRingBufInit(&h->ringBuf, buf, bufSize);

    if (args->path[0] == '\0') {
        PdiCdvdStream *cdvd = &h->cdvdStream;
        pdiCdvdInitStream(cdvd);
        cdvd->ringBuf = &h->ringBuf;
        cdvd->priority = 1;
        cdvd->lsn = args->offset;
        cdvd->sectors = args->size;
        cdvd->loop = 0;
        h->type = 0;
    } else {
        const char *path = args->path;
        PdiFileStream *fs = &h->fileStream;
        fs->file = pdiFileOpen(path, isWrite ? "w" : "r", 1);
        fs->ringBuf = &h->ringBuf;
        fs->offset = args->offset;
        fs->size = args->size;
        fs->chunkSize = bufSize >> 2;
        fs->loop = 0;
        h->type = isWrite ? 2 : 1;
    }

    return h;
}

static void pipeStart(PdiPipeHandle *h, int priority) {
    switch (h->type) {
    case 0:
        h->cdvdReq = pdiCdvdAcquire(1);
        pdiStartJoinThread(&h->cdvdStream.thread, pdiCdvdReadStreamThread,
                           priority, &h->cdvdStream);
        break;
    case 1:
        pdiStartJoinThread(&h->fileStream.thread, pdiFileReadThread,
                           priority, &h->fileStream);
        break;
    case 2:
        pdiStartJoinThread(&h->fileStream.thread, pdiFileWriteThread,
                           priority, &h->fileStream);
        break;
    }
}

static void pipeClose(PdiPipeHandle *h) {
    pdiRingBufAbort(&h->ringBuf);
    switch (h->type) {
    case 0:
        pdiCdvdRelease(h->cdvdReq);
        pdiJoinThread(&h->cdvdStream.thread);
        break;
    case 1:
    case 2:
        pdiJoinThread(&h->fileStream.thread);
        pdiFileClose(h->fileStream.file);
        break;
    }
    pdiRingBufDestroy(&h->ringBuf);
    pdiFreeMemory(h->buf);
    pdiFreeMemory(h);
}

static PdiPipeHandle *pipeOpen(PipeOpenArgs *args, int isWrite) {
    PdiPipeHandle *h = pipeCreate(args, isWrite);
    pipeStart(h, 95);
    return h;
}

static void pipeTransferEE(PipeRwArgs *args, int isWrite) {
    PdiSifStream sObj;
    PdiSifStream *s = &sObj;
    PdiRingBuf *rb = args->handle;
    int (*fn)(PdiSifStream *);

    s->ringBuf = rb;
    s->eeAddr = args->addr;
    s->size = args->size;
    s->chunkSize = rb->bufSize / 4;
    fn = isWrite ? pdiSifReadToRingBuf : pdiSifWriteFromRingBuf;
    fn(s);
}

static int pipeFileSize(const char *path) {
    int fd = open(path, SCE_RDONLY);
    if (fd < 0) {
        return -1;
    } else {
        int size = lseek(fd, 0, SCE_SEEK_END);
        close(fd);
        return size;
    }
}

static void *pipeStat(char *path, int checkGz) {
    PdiPipeState *p = &s_pipe;

    p->replyBuf[0] = pipeFileSize(path);
    p->replyBuf[1] = -1;
    if (checkGz != 0) {
        strcat(path, ".gz");
        p->replyBuf[1] = pipeFileSize(path);
    }
    return p->replyBuf;
}

static inline void pipeTransferSpu(PdiSpuRingStream *xfer, PipeRwArgs *rw) {
    PdiRingBuf *rb = rw->handle;

    xfer->ringBuf = rb;
    xfer->spuAddr = rw->addr;
    xfer->size = rw->size;
    xfer->chunkSize = rb->bufSize / 4;
    xfer->dir = 0;
    pdiSpuRingStreamRun(xfer);
}

static void *pipeRpcHandler(u_int fno, void *data, int size) {
    PdiPipeState *p = &s_pipe;
    PipeRpcBuf *buf = (PipeRpcBuf *)data;

    switch (fno) {
    case 0:
        return &s_pipeVersion;
    case 1:
        pipeClose((PdiPipeHandle *)buf->handle);
        break;
    case 2:
        p->replyBuf[0] = (int)pipeOpen(&buf->open, 0);
        return p->replyBuf;
    case 3:
        pipeTransferEE(&buf->rw, 0);
        break;
    case 4: {
        PdiSpuRingStream xfer;
        pipeTransferSpu(&xfer, &buf->rw);
        break;
    }
    case 5:
        p->replyBuf[0] = 0;
        return p->replyBuf;
    case 6:
        pipeTransferEE(&buf->rw, 1);
        break;
    case 7:
        return pipeStat(buf->path, 0);
    case 8:
        return pipeStat(buf->path, 1);
    }
    return NULL;
}

void pdiPipeRpcThread(void *arg) {
    PdiPipeState *p = &s_pipe;

    sceSifSetRpcQueue(&p->queueData, GetThreadId());
    sceSifRegisterRpc(&p->serveData, 0x50444950, pipeRpcHandler, &p->rpcBuf,
                      NULL, NULL, &p->queueData);
    sceSifRpcLoop(&p->queueData);
}
