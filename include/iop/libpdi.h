#ifndef IOP_LIBPDI_H
#define IOP_LIBPDI_H

#include "iop/kernel.h"

/*
 * Polyphony Digital IOP foundation library (`libpdi`, module `PDI_Library` v0x010a).
 *
 * Export table layout (102 ordinals, 0..101):
 *   0..3   : reserved / _retonly
 *   4      : pdiMemcpy
 *   5..10  : file I/O (open, close, read, write, seek, tell)
 *   11..15 : memory allocation (alloc, allocLast, allocRange, free, setDebug)
 *   16..29 : thread & joinable thread helpers (19 = _retonly)
 *   30..35 : semaphore wrappers
 *   36..47 : SIF EE<->IOP DMA & SIF ring-buffer streaming (38,41,43,45..47 = _retonly)
 *   48..55 : file ring-buffer streaming (50,52,54,55 = _retonly)
 *   56..64 : double-buffer producer/consumer sync (60,61 = _retonly)
 *   65..94 : thread-safe ring buffer / pipe (77,78,93,94 = _retonly)
 *   95..98 : system clock & calendar date (97 = _retonly)
 *   99..101: release debug stubs (100 & 101 share pdiDebugNoop)
 */

typedef struct PdiFile {
    char *path;
    int fd;
    unsigned char retry;
} PdiFile;

typedef struct PdiJoinThread {
    int thid;
    int sema;
} PdiJoinThread;

typedef struct PdiDoubleBuf {
    int readWaitThid;
    int writeWaitThid;
    short count;
    unsigned char emptyFlag;
    unsigned char fullFlag;
} PdiDoubleBuf;

typedef struct PdiRingBuf {
    int sema;
    int writeWaitThid;
    int readWaitThid;
    unsigned char *buf;
    int bufSize;
    int used;
    int writePos;
    int readPos;
    unsigned char hasWriteJmp;
    unsigned char hasReadJmp;
    unsigned char aborted;
    unsigned char eof;
    jmp_buf writeJmp;
    jmp_buf readJmp;
} PdiRingBuf;

typedef struct PdiFileStream {
    PdiFile *file;
    PdiRingBuf *ringBuf;
    int offset;
    unsigned int size;
    unsigned int chunkSize;
    int loop;
    PdiJoinThread thread;
} PdiFileStream;

typedef struct PdiSifStream {
    PdiRingBuf *ringBuf;
    unsigned int eeAddr;
    int size;
    int chunkSize;
    PdiJoinThread thread;
} PdiSifStream;

/* ord 4: fast R3000A assembly memcpy */
extern void *pdiMemcpy(void *dst, const void *src, unsigned int size);

/* ords 5..10: retrying ioman file wrappers */
extern PdiFile *pdiFileOpen(const char *path, const char *mode, unsigned char retry); /* ord 5 */
extern void pdiFileClose(PdiFile *file);                                              /* ord 6 */
extern int pdiFileRead(PdiFile *file, void *buf, int size);                           /* ord 7 */
extern int pdiFileWrite(PdiFile *file, const void *buf, int size);                    /* ord 8 */
extern int pdiFileSeek(PdiFile *file, int offset, int whence);                        /* ord 9 */
extern int pdiFileTell(PdiFile *file);                                                /* ord 10 */

/* ords 11..15: interrupt-guarded sysmem allocators */
extern void *pdiAllocMemory(int size);                                                /* ord 11 */
extern void *pdiAllocMemoryLast(int size);                                            /* ord 12 */
extern void *pdiAllocMemoryRange(unsigned int minSize, unsigned int alignUnit,
                                 unsigned int maxSize, unsigned int *outSize);        /* ord 13 */
extern int pdiFreeMemory(void *ptr);                                                  /* ord 14 */
extern void pdiSetMemoryDebug(int enabled);                                           /* ord 15 */

/* ords 16..18, 20..29: thread & joinable thread helpers (ord 19 = _retonly) */
extern int pdiCreateThread(struct ThreadParam *param);                                /* ord 16 */
extern int pdiCreateThreadSimple(void (*entry)(void *), int priority);                /* ord 17 */
extern void pdiStartThread(int thid, void *arg);                                      /* ord 18 */
extern void pdiDeleteThread(int thid);                                                /* ord 20 */
extern void pdiSleepThread(void);                                                     /* ord 21 */
extern int pdiWakeupThread(int thid);                                                 /* ord 22 */
extern int pdiChangeThreadPriority(int thid, int priority);                           /* ord 23 */
extern int pdiRotateThreadReadyQueue(int priority);                                   /* ord 24 */
extern int pdiCreateAndStartThread(struct ThreadParam *param, void *arg);             /* ord 25 */
extern int pdiCreateAndStartThreadSimple(void (*entry)(void *), int priority,
                                         void *arg);                                  /* ord 26 */
extern void pdiStartJoinThread(PdiJoinThread *jt, void (*entry)(void *),
                               int priority, void *arg);                              /* ord 27 */
extern void pdiJoinThread(PdiJoinThread *jt);                                         /* ord 28 */
extern void pdiExitJoinThread(PdiJoinThread *jt);                                     /* ord 29 */

/* ords 30..35: semaphore wrappers */
extern int pdiCreateSema(int initCount);                                              /* ord 30 */
extern int pdiCreateSemaEx(unsigned int attr, int initCount, int maxCount,
                           unsigned int option);                                      /* ord 31 */
extern int pdiDeleteSema(int semid);                                                  /* ord 32 */
extern int pdiWaitSema(int semid);                                                    /* ord 33 */
extern int pdiPollSema(int semid);                                                    /* ord 34 */
extern int pdiSignalSema(int semid);                                                  /* ord 35 */

/* ords 36, 37, 39, 40, 42, 44: SIF DMA & EE<->ringbuf streaming (38,41,43,45..47 = _retonly) */
extern void pdiSifReadEE(void *iopDst, void *eeSrc, unsigned int size);               /* ord 36 */
extern void pdiSifWriteEE(void *iopSrc, void *eeDst, unsigned int size);              /* ord 37 */
extern int pdiSifReadToRingBuf(PdiSifStream *stream);                                 /* ord 39 */
extern int pdiSifWriteFromRingBuf(PdiSifStream *stream);                              /* ord 40 */
extern void pdiSifReadThread(void *arg);                                              /* ord 42 */
extern void pdiSifWriteThread(void *arg);                                             /* ord 44 */

/* ords 48, 49, 51, 53: file<->ringbuf streaming (50,52,54,55 = _retonly) */
extern int pdiFileReadToRingBuf(PdiFileStream *stream);                               /* ord 48 */
extern int pdiFileWriteFromRingBuf(PdiFileStream *stream);                            /* ord 49 */
extern void pdiFileReadThread(void *arg);                                             /* ord 51 */
extern void pdiFileWriteThread(void *arg);                                            /* ord 53 */

/* ords 56..59, 62..64: double-buffer sync (60,61 = _retonly) */
extern void pdiDoubleBufInit(PdiDoubleBuf *db);                                       /* ord 56 */
extern void pdiDoubleBufWakeAll(PdiDoubleBuf *db);                                    /* ord 57 */
extern int pdiDoubleBufConsume(PdiDoubleBuf *db, int wait);                           /* ord 58 */
extern int pdiDoubleBufProduce(PdiDoubleBuf *db, int wait);                           /* ord 59 */
extern void pdiDoubleBufFlush(PdiDoubleBuf *db);                                      /* ord 62 */
extern int pdiDoubleBufTakeEmptyFlag(PdiDoubleBuf *db);                               /* ord 63 */
extern int pdiDoubleBufTakeFullFlag(PdiDoubleBuf *db);                                /* ord 64 */

/* ords 65..76, 79..92: thread-safe ring buffer / pipe (77,78,93,94 = _retonly) */
extern void pdiRingBufInit(PdiRingBuf *rb, void *buf, int size);                      /* ord 65 */
extern void pdiRingBufReset(PdiRingBuf *rb);                                          /* ord 66 */
extern void pdiRingBufAbort(PdiRingBuf *rb);                                          /* ord 67 */
extern void pdiRingBufSetEof(PdiRingBuf *rb);                                         /* ord 68 */
extern void pdiRingBufWaitEof(PdiRingBuf *rb);                                        /* ord 69 */
extern void pdiRingBufDestroy(PdiRingBuf *rb);                                        /* ord 70 */
extern void pdiRingBufAbortWrite(PdiRingBuf *rb);                                     /* ord 71 */
extern void pdiRingBufAbortRead(PdiRingBuf *rb);                                      /* ord 72 */
extern void pdiRingBufWaitWrite(PdiRingBuf *rb, int minFree);                         /* ord 73 */
extern void pdiRingBufWaitRead(PdiRingBuf *rb, int minUsed);                          /* ord 74 */
extern void *pdiRingBufGetWritePtr(PdiRingBuf *rb);                                   /* ord 75 */
extern void *pdiRingBufGetReadPtr(PdiRingBuf *rb);                                    /* ord 76 */
extern int pdiRingBufGetWritableLinear(PdiRingBuf *rb);                               /* ord 79 */
extern int pdiRingBufGetReadableLinear(PdiRingBuf *rb);                               /* ord 80 */
extern void pdiRingBufCommitWrite(PdiRingBuf *rb, int size);                          /* ord 81 */
extern void pdiRingBufCommitRead(PdiRingBuf *rb, int size);                           /* ord 82 */
extern void pdiRingBufWrite(PdiRingBuf *rb, int size, const void *src);               /* ord 83 */
extern void pdiRingBufRead(PdiRingBuf *rb, int size, void *dst);                      /* ord 84 */
extern int pdiRingBufGetU8Raw(PdiRingBuf *rb);                                        /* ord 85 */
extern int pdiRingBufGetU8(PdiRingBuf *rb);                                           /* ord 86 */
extern int pdiRingBufGetU16(PdiRingBuf *rb);                                          /* ord 87 */
extern unsigned int pdiRingBufGetU32(PdiRingBuf *rb);                                 /* ord 88 */
extern unsigned long long pdiRingBufGetU64(PdiRingBuf *rb);                           /* ord 89 */
extern void pdiRingBufPutU8(PdiRingBuf *rb, int value);                               /* ord 90 */
extern void pdiRingBufCopy(PdiRingBuf *dst, PdiRingBuf *src, int size);               /* ord 91 */
extern int pdiRingBufIsEof(PdiRingBuf *rb);                                           /* ord 92 */

/* ords 95, 96, 98: system clock & calendar date (ord 97 = _retonly) */
extern unsigned long long pdiGetSystemTime(void);                                     /* ord 95 */
extern unsigned long pdiGetSystemTimeSec(void);                                       /* ord 96 */
extern unsigned int pdiDateToDays(unsigned int year, unsigned int month,
                                  unsigned int day);                                  /* ord 98 */

/* ords 99..101: debug release stubs */
extern const char *pdiGetDebugName(void);                                             /* ord 99 */
extern void pdiDebugNoop(void);                                                       /* ords 100, 101 */

#endif /* IOP_LIBPDI_H */
