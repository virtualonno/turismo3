#pragma implementation "mpegif.h"
#include "core/movie/mpegif.h"
#include "core/movie/frame_queue.h"
#include "core/movie/video_packet.h"
#include "core/system/audio_rpc.h"
#include "core/system/pdi_mpeg_rpc.h"
#include "core/system/pdistd_heap.h"
#include "gt3/edition.h"
#include <eekernel.h>
#include <string.h>

namespace mpeg {
extern int streamMutex, streamState;
extern int inputReady;
extern int queueFilled;
extern int waitingThread;
extern int stopRequested;
extern int audioBusy;

extern const SemaParam mutexParam = { 0, 1, 1, 0, 0, 0 };
extern const SemaParam readyParam = { 0, 1, 0, 0, 0, 0 };

void configureInput(int blocks, int bytes);
void *allocDmaBuffer(unsigned int size);
void freeDmaBuffer(void *data);
void releaseDmaBuffers();
void *getDecoderBuffer(int index);
int inputCapacity();
Decoder *createDecoder(int width, int height, int readerPriority, int priority);
}

extern "C" void mpegInitEu(int w, int h);

#if GT3_SHARED_MPEG_BUFFERS
int g_euMpegInit = 0;

void initEuMpegDecoder(unsigned int width, unsigned int height) {
    g_euMpegInit = 1;
    mpegInitEu(width, height);
}

void shutdownMpegBuffers() {
    mpeg::releaseDmaBuffers();
}
#endif
// This lookup passes the two output addresses in EE integer argument slots.
int readDatabaseFileRetry(const char *path, int *sector, int *size, char *devicePath);
int mpegPlayerPosition(unsigned int);
int mpegPlayerFrameCount(unsigned int);

extern int _gp;

struct MpegChunk32K {
    char data[0x8000];
};

enum {
    ScratchpadBase = 0x70000000,
    MpegThreadStackOffset = 0x1700,
};

static inline void *acquireStreamBuffer() {
#if GT3_SHARED_MPEG_BUFFERS
    return mpeg::getDecoderBuffer(0);
#else
    return mpeg::allocDmaBuffer(0x8000);
#endif
}

static inline void releaseStreamBuffer(void *buf) {
#if !GT3_SHARED_MPEG_BUFFERS
    mpeg::freeDmaBuffer(buf);
#else
    (void)buf;
#endif
}

mpegif::mpegif(int *prio, int w, int h) {
#if GT3_SHARED_MPEG_BUFFERS
    if (!g_euMpegInit) {
        mpegInitEu(w, h);
    }
#endif
    SemaParam *sp1 = const_cast<SemaParam *>(&mpeg::mutexParam);
    mpeg::streamMutex = CreateSema(sp1);
    // Publish the semaphore before resetting the sleeping thread ID.
    volatile int &ready = mpeg::inputReady;
    volatile int &waiting = mpeg::waitingThread;
    ready = CreateSema(const_cast<SemaParam *>(&mpeg::readyParam));
    waiting = -1;
    mpeg::queueFilled = 0;
    mpeg::stopRequested = 0;
    mpeg::streamState = 0;
    this->width = w;
    this->height = h;
#if GT3_DYNAMIC_MPEG_INPUT_SIZE
    mpeg::configureInput((h >= 481) ? 4 : 5, 14);
#endif
    this->stack = (void *)(ScratchpadBase + MpegThreadStackOffset);
    this->highPriority = prio[0];
    this->preloadPriority = prio[1];
    this->streamPriority = prio[2];
    this->decoderPriority = prio[3];
    this->threadId = -1;
    this->waitThreadSema = CreateSema(sp1);
    this->waitThreadId = -1;
    this->status = 0;
    this->streamReserved = 0;
    memset(this->requestedFile, 0, 0x40);
    memset(this->path, 0, 0x40);
    memset(this->currentFile, 0, 0x40);
    memset(this->fileInfo, 0, 0x40);
    this->isMemory = 0;
    this->startSector = 0;
    this->player = 0;
}

mpegif::~mpegif() {
#if GT3_SHARED_MPEG_BUFFERS
    if (!g_euMpegInit) mpeg::releaseDmaBuffers();
#endif
    DeleteSema(mpeg::inputReady);
    mpeg::inputReady = -1;
    DeleteSema(waitThreadSema);
    waitThreadSema = -1;
    DeleteSema(mpeg::streamMutex);
    mpeg::streamMutex = -1;
}

void mpegif::preload(const char *name, int size) {
    int tid = GetThreadId();
    const unsigned char *data;
    int bytes;
    unsigned long pts, dts;

    this->startSector = (int)pdistd::memalign(0x40, size);
    readDatabaseFileRetry(name, (int *)&this->fileSectorStart, (int *)&this->fileSize, (char *)this->fileInfo);
    strncpy(this->currentFile, name, 0x40);
    int endAddr = this->startSector + size;
    int oldPrio = ChangeThreadPriority(tid, this->preloadPriority);
    unsigned int alignedSize = ((unsigned long)this->fileSize + 0x7ffUL) >> 11;
    this->curSector = this->startSector;
    pdimpeg::open(1, this->fileSectorStart, alignedSize, this->fileInfo);
    void *buf = acquireStreamBuffer();
    do {
        pdimpeg::read(buf, 0x8000);
        *(MpegChunk32K *)this->curSector = *(const MpegChunk32K *)buf;
        int i = 0;
        unsigned char *chunk = (unsigned char *)buf;
        do {
            if (mpeg::parseVideoPacket(chunk, &data, &bytes, &pts, &dts) != 0) {
                goto done;
            }
            i++;
            chunk += 0x1000;
        } while (i < 8);
        this->curSector += 0x8000;
    } while ((unsigned int)this->curSector < (unsigned int)endAddr);
done:
    ChangeThreadPriority(tid, oldPrio);
    releaseStreamBuffer(buf);
    pdimpeg::close();
    this->curSector = this->startSector;
}

void mpegif::freePreload(void) {
    pdistd::free((void *)this->startSector);
    this->startSector = 0;
    this->isMemory = 0;
}

int mpegif::sendCmd(int cmd, const char *name) {
    int tid = GetThreadId();
    int oldPrio = ChangeThreadPriority(tid, this->highPriority);
    int ret;
    if (cmd == 2 && strncmp(name, this->requestedFile, 0x40) == 0) {
        return 1;
    }
    WaitSema(mpeg::streamMutex);
    if (cmd == 3 && this->status == 4) {
        ret = 0;
    } else if (cmd != 4 && mpeg::streamState != 4) {
        ret = 1;
    } else {
        switch (cmd) {
        case 1:
        case 2:
            if (!this->isMemory) {
                strncpy(this->requestedFile, name, 0x40);
            }
            this->status = 2;
            break;
        case 0:
        case 3:
            this->status = 3;
            break;
        case 4:
            ret = this->status;
            goto unlock;
        }
        player->cancelWait();
        ret = 0;
        mpeg::streamState = 1;
    }
unlock:
    SignalSema(mpeg::streamMutex);
    ChangeThreadPriority(tid, oldPrio);
    return ret;
}

void mpegif::startThread(const char *name, int useAudioWait, int playMode) {
    ThreadParam tp;
    this->useAudioWait = useAudioWait;
    this->playMode = playMode;
    if (!this->isMemory) {
        strncpy(this->requestedFile, name, 0x40);
        readDatabaseFileRetry(this->requestedFile, (int *)&this->fileSectorStart, (int *)&this->fileSize, this->path);
    }
    tp.option = 0;
    tp.entry = mpegif::threadEntry;
    tp.stack = this->stack;
    tp.stackSize = 0xc00;
    tp.initPriority = this->streamPriority;
    tp.gpReg = &_gp;
    int tid = CreateThread(&tp);
    this->threadId = tid;
    StartThread(tid, this);
}

int mpegif::getPos(int *outPos, int *outCount) {
    if (!mpeg::queueFilled) {
        return 1;
    }
    if (outPos) {
        *outPos = mpegPlayerPosition((unsigned)player);
    }
    if (outCount) {
        *outCount = mpegPlayerFrameCount((unsigned)player);
    }
    return 0;
}

int mpegif::control(const char *name, int useAudioWait, int playMode, int cmd) {
    if (this->threadId == -1) {
        this->startThread(name, useAudioWait, playMode);
        return 0;
    } else {
        return this->sendCmd(cmd, name);
    }
}

int mpegif::checkStatus(void) {
    if (!mpeg::stopRequested && mpeg::queueFilled) {
        return (int)player->readFrame();
    }
    return 0;
}

void mpegif::cmd2(void) {
    if (mpeg::queueFilled) {
        player->releaseFrame();
    }
}

void mpegif::abort(void) {
    mpeg::stopRequested = 1;
}

#if GT3_SHARED_MPEG_BUFFERS
int isEuMpegQueueFilled() {
    return mpeg::queueFilled != 0;
}
#endif

float mpegif::getProgress(void) {
    if (!mpeg::queueFilled) {
        return 0.0f;
    }
    unsigned int pos = (unsigned int)player->bufferedBytes();
    unsigned int total = (unsigned int)mpeg::inputCapacity();
    return (float)pos / (float)total;
}

void mpegif::sleepWait(void) {
    WaitSema(this->waitThreadSema);
    this->waitThreadId = GetThreadId();
    SignalSema(this->waitThreadSema);
    SleepThread();
}

void mpegif::wakeupCheck(void) {
    WaitSema(this->waitThreadSema);
    if (this->waitThreadId == -1) {
        SignalSema(this->waitThreadSema);
        return;
    }
    unsigned int pos = (unsigned int)player->bufferedBytes();
    unsigned int total = (unsigned int)mpeg::inputCapacity();
    if ((int)((pos * 10) / total) >= 9) {
        WakeupThread(this->waitThreadId);
        this->waitThreadId = -1;
    }
    SignalSema(this->waitThreadSema);
}

void mpegif::threadEntry(void *arg) {
    ((mpegif *)arg)->runLoop();
}

void mpegif::runLoop(void) {
#if GT3_DUAL_MPEG_RPC
    this->status = 0;
#endif
    switch (this->playMode) {
    case 1:
        this->streamLoop();
        break;
    case 0:
        for (;;) {
            this->streamLoop();
            ChangeThreadPriority(this->threadId, this->highPriority);
            if (this->status != 2) {
                goto out;
            }
            if (!this->isMemory) {
                readDatabaseFileRetry(this->requestedFile, (int *)&this->fileSectorStart, (int *)&this->fileSize, this->path);
            }
            this->status = 1;
            ChangeThreadPriority(this->threadId, this->streamPriority);
        }
    }
out:
    this->status = 4;
    this->threadId = -1;
    ExitDeleteThread();
}

void mpegif::streamLoop(void) {
    int local = 0;
    int mem = this->isMemory;
    if (this->useAudioWait == 0) {
        local = 1;
    } else {
        pdibgm::setVolume(1.0f);
    }
    local |= 2;
    this->player = mpeg::createDecoder(this->width, this->height, this->highPriority, this->decoderPriority);
    mpeg::stopRequested = 0;
    mpeg::queueFilled = 0;
    if (mem) {
        this->curSector = this->startSector;
    } else {
        unsigned int aligned = ((unsigned long)this->fileSize + 0x7ffUL) >> 11;
        pdimpeg::open(local, this->fileSectorStart, aligned, this->path);
    }
    void *buf = acquireStreamBuffer();
    int r;
    int i;
    WaitSema(mpeg::inputReady);
    while (1) {
        this->wakeupCheck();
        if (mem) {
            *(MpegChunk32K *)buf = *(const MpegChunk32K *)this->curSector;
            this->curSector += 0x8000;
        } else {
            ChangeThreadPriority(this->threadId, this->preloadPriority);
            mpeg::audioBusy = 1;
            pdimpeg::read(buf, 0x8000);
            mpeg::audioBusy = 0;
            ChangeThreadPriority(this->threadId, this->streamPriority);
        }
        for (i = 0; i < 8; i++) {
            do {
                r = player->submitPacket((unsigned char *)buf + (i << 12));
                switch (r) {
                case 0:
                    break;
                case 1:
                    goto done;
                case 2:
                    if (mem) {
                        this->curSector = this->startSector;
                        goto next_buf;
                    }
                    r = 0;
                    if (this->playMode == 1) {
                        WaitSema(mpeg::streamMutex);
                        mpeg::streamState = 1;
                        SignalSema(mpeg::streamMutex);
                    }
                    break;
                case 3:
                    mpeg::waitingThread = this->threadId;
                    SleepThread();
                    mpeg::waitingThread = -1;
                    break;
                }
            } while (r != 0);
        }
    next_buf:
        if (!mpeg::stopRequested) {
            if (!mpeg::queueFilled) {
                if (player->full()) {
                    mpeg::queueFilled = 1;
                }
            }
        }
    }
done:
    mpeg::queueFilled = 0;
    releaseStreamBuffer(buf);
    if (!mem) {
        pdimpeg::close();
    }
    player->cancelWait();
    player->shutdown();
}

int mpegif::isPlaying(void) {
    return this->sendCmd(4, 0) != 4;
}

int mpegif::isWaiting(void) {
    int st = this->sendCmd(4, 0);
    return (st != 1 && st != 4);
}

void mpegif::stop(void) {
    this->sendCmd(3, 0);
}

int mpegif::play2(const char *name, int useAudioWait, int playMode) {
    this->isMemory = 0;
    return this->control(name, useAudioWait, playMode, 2);
}

int mpegif::play(const char *name, int useAudioWait, int playMode) {
    if (this->startSector != 0 && strcmp(name, this->currentFile) == 0) {
        this->isMemory = 1;
        return this->control(0, 0, playMode, 1);
    }
    this->isMemory = 0;
    return this->control(name, useAudioWait, playMode, 1);
}

struct MpegStreamSyncState {
    unsigned char reserved[272];
    unsigned int decodedFrames;
    unsigned int syncedFrames;
};

unsigned int syncMpegStreamFrameCount(unsigned int param_0) {
    struct MpegStreamSyncState *val_1;
    int val_2;

    val_1 = (struct MpegStreamSyncState *)param_0;
    val_2 = val_1->decodedFrames;
    val_1->syncedFrames = val_2;
    return (unsigned long)val_2;
}
