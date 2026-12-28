#include "pdi/pdicdvd/pdicdvd_internal.h"

typedef struct DiscStamp {
    u_int lsn;
    u_int checksum;
} DiscStamp;

typedef struct CdvdManager {
    int breakSema;
    int workSema;
    int listSema;
    DiscStamp discStamp;
    sceCdCBFunc prevCallback;
    int readThreadId;
    int lastError;
    PdiCdvdRequest *head;
    PdiCdvdRequest *tail;
    u_int clockStat;
    u_int clockBase;
    u_int clockInitSysSec;
} CdvdManager;

static CdvdManager s_mgr;
static sceCdRMode s_cdMode = { 1, SCECdSpinMax, SCECdSecS2048, 0 };
static int s_initialized = 0;

static u_int sectorChecksum(const u_char *buf) {
    u_int sum = 0;
    int i;

    for (i = 0; i < 2048; i++) {
        sum += buf[i] * (i + 1);
    }
    return sum;
}

static void readCallback(int reason) {
    (void)reason;
    pdiWakeupThread(s_mgr.readThreadId);
}

static int readSectors(void *buf, u_int lsn, u_int sectors) {
    CdvdManager *mgr = &s_mgr;

    mgr->lastError = -1;
    mgr->prevCallback = sceCdCallback(readCallback);
    mgr->readThreadId = GetThreadId();
    if (sceCdRead(lsn, sectors, buf, &s_cdMode) != 0) {
        pdiSleepThread();
        mgr->lastError = sceCdGetError();
    }
    mgr->readThreadId = 0;
    sceCdCallback(mgr->prevCallback);
    return mgr->lastError == 0;
}

static void initManager(void) {
    CdvdManager *mgr = &s_mgr;

    memset(mgr, 0, sizeof(CdvdManager));
    mgr->breakSema = pdiCreateSema(0);
    mgr->workSema = pdiCreateSema(0);
    mgr->listSema = pdiCreateSema(1);
}

void pdiCdvdClearDiscCheck(void) {
    s_mgr.discStamp.lsn = 0;
}

void pdiCdvdSetDiscCheck(const u_int *stamp) {
    s_mgr.discStamp = *(const DiscStamp *)stamp;
}

void pdiCdvdInitRequest(PdiCdvdRequest *req) {
    memset(req, 0, sizeof(PdiCdvdRequest));
    req->doneSema = pdiCreateSema(0);
}

void pdiCdvdEnqueueRequest(PdiCdvdRequest *req) {
    CdvdManager *mgr = &s_mgr;
    PdiCdvdRequest *prev = NULL;
    PdiCdvdRequest *cur;

    pdiWaitSema(mgr->listSema);
    for (cur = mgr->head; cur != NULL; cur = cur->next) {
        if (req == cur) {
            goto unlock;
        }
        if (req->priority < cur->priority) {
            break;
        }
        if (req->priority == cur->priority && cur->buf == NULL) {
            break;
        }
        prev = cur;
    }

    pdiPollSema(req->doneSema);
    req->queued = 1;
    req->prev = prev;
    req->next = cur;
    if (prev == NULL) {
        mgr->head = req;
    } else {
        prev->next = req;
    }
    if (cur == NULL) {
        mgr->tail = req;
    } else {
        cur->prev = req;
    }

unlock:
    pdiSignalSema(mgr->listSema);
    pdiSignalSema(mgr->workSema);
}

static void unlinkRequest(PdiCdvdRequest *req) {
    CdvdManager *mgr = &s_mgr;
    PdiCdvdRequest *prev = req->prev;
    PdiCdvdRequest *next = req->next;

    req->queued = 0;
    req->active = 0;
    if (prev == NULL) {
        mgr->head = next;
    } else {
        prev->next = next;
    }
    if (next == NULL) {
        mgr->tail = prev;
    } else {
        next->prev = prev;
    }
    pdiSignalSema(req->doneSema);
}

void pdiCdvdDequeueRequest(PdiCdvdRequest *req) {
    CdvdManager *mgr = &s_mgr;

    pdiWaitSema(mgr->listSema);
    if (req->queued) {
        unlinkRequest(req);
    }
    pdiSignalSema(mgr->listSema);
    if (req->buf == NULL) {
        pdiSignalSema(mgr->workSema);
    }
}

void pdiCdvdWaitRequest(PdiCdvdRequest *req) {
    CdvdManager *mgr = &s_mgr;
    int queued;

    pdiWaitSema(mgr->listSema);
    queued = req->queued;
    pdiSignalSema(mgr->listSema);
    if (queued) {
        pdiWaitSema(req->doneSema);
    }
}

void pdiCdvdReadSync(PdiCdvdRequest *req) {
    pdiCdvdEnqueueRequest(req);
    pdiCdvdWaitRequest(req);
}

void pdiCdvdCancelRequest(PdiCdvdRequest *req) {
    CdvdManager *mgr = &s_mgr;

    pdiWaitSema(mgr->listSema);
    if (req->queued) {
        if (!req->active) {
            unlinkRequest(req);
        } else {
            req->retry = 0;
            pdiSignalSema(mgr->breakSema);
        }
    }
    pdiSignalSema(mgr->listSema);
}

PdiCdvdRequest *pdiCdvdAcquire(int priority) {
    PdiCdvdRequest *req = (PdiCdvdRequest *)pdiAllocMemoryLast(sizeof(PdiCdvdRequest));

    pdiCdvdInitRequest(req);
    req->priority = (u_char)priority;
    pdiCdvdEnqueueRequest(req);
    return req;
}

void pdiCdvdRelease(PdiCdvdRequest *req) {
    pdiCdvdDequeueRequest(req);
    pdiDeleteSema(req->doneSema);
    pdiFreeMemory(req);
}

void pdiCdvdStub20(void) {
}

void pdiCdvdInitStream(PdiCdvdStream *stream) {
    memset(stream, 0, sizeof(PdiCdvdStream));
    stream->retry = 1;
}

void pdiCdvdReadStream(PdiCdvdStream *stream) {
    PdiCdvdRequest req;
    PdiCdvdRequest *reqp = &req;
    PdiRingBuf *rb = stream->ringBuf;

    stream->error = 0;
    pdiCdvdInitRequest(reqp);
    reqp->retry = stream->retry;
    reqp->priority = (u_char)stream->priority;

    rb->hasWriteJmp = 1;
    if (setjmp(rb->writeJmp) == 0) {
        if (stream->sectors == 0) {
            stream->loop = 0;
        }
        {
            int errFlag = 1;

            do {
                int remaining = stream->sectors;
                u_int lsn = stream->lsn;

                while (remaining != 0) {
                    int n;

                    pdiRingBufWaitWrite(rb, 2048);
                    n = pdiRingBufGetWritableLinear(rb) / 2048;
                    n = (n < remaining) ? n : remaining;
                    if (n == 0) {
                        goto done;
                    }
                    reqp->lsn = lsn;
                    reqp->sectors = (u_int)n;
                    reqp->buf = pdiRingBufGetWritePtr(rb);
                    pdiCdvdReadSync(reqp);
                    if (reqp->error != 0) {
                        stream->error = (u_char)errFlag;
                        pdiRingBufAbort(rb);
                        goto done;
                    }
                    pdiRingBufCommitWrite(rb, n * 2048);
                    lsn += (u_int)n;
                    remaining -= n;
                }
            } while (stream->loop);
        }
        pdiRingBufSetEof(rb);
    }

done:
    pdiDeleteSema(reqp->doneSema);
}

void pdiCdvdReadStreamThread(void *arg) {
    PdiCdvdStream *stream = (PdiCdvdStream *)arg;

    pdiCdvdReadStream(stream);
    pdiExitJoinThread(&stream->thread);
}

static void waitDiskReady(void) {
    while (sceCdDiskReady(1) != SCECdComplete) {
        DelayThread(10000);
    }
}

static void ejectTray(void) {
    u_int tray;

    waitDiskReady();
    while (sceCdTrayReq(SCECdTrayOpen, &tray) == 0) {
    }
}

static u_int checkTrayOpened(void) {
    u_int tray;

    while (sceCdTrayReq(SCECdTrayChk, &tray) == 0) {
    }
    return tray;
}

static void verifyDisc(void *buf) {
    CdvdManager *mgr = &s_mgr;

    if (checkTrayOpened()) {
        while (mgr->discStamp.lsn != 0) {
            DelayThread(10000);
            waitDiskReady();
            if (readSectors(buf, mgr->discStamp.lsn, 1)) {
                FlushDcache();
                if (sectorChecksum((const u_char *)buf) == mgr->discStamp.checksum) {
                    break;
                }
                ejectTray();
            }
        }
    }
    waitDiskReady();
}

static void readThread(void *arg) {
    CdvdManager *mgr = &s_mgr;

    (void)arg;
    for (;;) {
        PdiCdvdRequest *req;

        pdiWaitSema(mgr->workSema);
        for (;;) {
            pdiWaitSema(mgr->listSema);
            req = mgr->head;
            if (req != NULL) {
                req->active = 1;
            }
            pdiSignalSema(mgr->listSema);
            if (req == NULL || req->buf == NULL) {
                break;
            }
            if (req->sectors != 0) {
                int ok;
                int err;
                do {
                    verifyDisc(req->buf);
                    ok = readSectors(req->buf, req->lsn, req->sectors);
                    err = mgr->lastError;
                } while (!ok && req->retry);
                req->error = err;
            }
            pdiCdvdDequeueRequest(req);
        }
    }
}

static void breakThread(void *arg) {
    CdvdManager *mgr = &s_mgr;

    (void)arg;
    for (;;) {
        pdiWaitSema(mgr->breakSema);
        sceCdBreak();
    }
}

static void initClock(void) {
    CdvdManager *mgr = &s_mgr;
    sceCdCLOCK rtc;
    u_int sysSec;

    while (sceCdReadClock(&rtc) == 0) {
        DelayThread(1000);
    }
    mgr->clockStat = rtc.stat;
    sysSec = pdiGetSystemTimeSec();
    mgr->clockInitSysSec = sysSec;
    if (rtc.stat != 0) {
        mgr->clockBase = sysSec;
    } else {
        u_int days = pdiDateToDays(btoi(rtc.year), btoi(rtc.month), btoi(rtc.day));
        u_int sec = ((btoi(rtc.hour) * 60 + btoi(rtc.minute)) * 60) + btoi(rtc.second);
        mgr->clockBase = days * 86400 + sec - sysSec;
    }
}

void pdiCdvdGetClock(u_int *out) {
    u_int sysSec = pdiGetSystemTimeSec();

    out[0] = s_mgr.clockBase + sysSec;
    out[1] = s_mgr.clockStat;
}

void pdiCdvdInit(void) {
    if (!s_initialized) {
        s_initialized = 1;
        initManager();
        initClock();
        pdiCreateAndStartThreadSimple(readThread, 25, NULL);
        pdiCreateAndStartThreadSimple(breakThread, 78, NULL);
        pdiCreateAndStartThreadSimple(pdiCdvdRpcThread, 79, NULL);
        pdiCreateAndStartThreadSimple(pdiCdvdClockRpcThread, 79, NULL);
    }
}
