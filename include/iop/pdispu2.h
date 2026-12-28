#ifndef IOP_PDISPU2_H
#define IOP_PDISPU2_H

#include "iop/libpdi.h"
#include "iop/libsd.h"

/*
 * Polyphony Digital SPU2 audio & streaming manager (`pdispu2`, module
 * `PDI_SPU2_Manager` v0x0109).
 *
 * Export table layout (64 ordinals, 0..63):
 *   0..3   : reserved / _retonly
 *   4..6   : stereo volume calculation (7..8 = _retonly)
 *   9..14  : volume controller setters & apply callback
 *   15..16 : sample-rate busy wait & safe double-read SPU2 address query
 *   17..23 : SPU2 core IRQ enable/disable & batched voice key-on/key-off
 *   24..28 : SPU2 DMA channel & core IRQ allocator + IRQ handler registration
 *   29..38 : queued SPU2 voice DMA & ring-buffer<->SPU2 streaming
 *            (31, 33, 34, 36, 37, 39, 40 = _retonly)
 *   41..51 : stream playback clock, range synchronization & pause control
 *   52..55 : double-buffered SPU2 voice ADPCM stereo streaming (54, 56, 57 = _retonly)
 *   58..61 : double-buffered SPU2 block-transfer PCM streaming (60, 62, 63 = _retonly)
 */

typedef struct PdiSpuVolume {
    int master;
    int left;
    int right;
    int scale;
    int gate;
} PdiSpuVolume;

typedef struct PdiSpuVolCtrl {
    PdiSpuVolume *vol;
    void (*callback)(void *arg, PdiSpuVolume *vol);
    void *arg;
} PdiSpuVolCtrl;

typedef struct PdiSpuDmaReq {
    struct PdiSpuDmaReq *prev;
    struct PdiSpuDmaReq *next;
    int doneSema;
    void *iopAddr;
    u_int spuAddr;
    u_int size;
    int dir;
} PdiSpuDmaReq;

typedef struct PdiSpuRingStream {
    PdiJoinThread thread;
    PdiRingBuf *ringBuf;
    u_int spuAddr;
    int size;
    int chunkSize;
    int dir;
} PdiSpuRingStream;

typedef struct PdiSpuClock {
    int sema;
    int sampleRate;
    int loopSamples;
    int stepSamples;
    int curSamples;
    int loopCount;
    long long curUsec;
    long long startUsec;
    long long endUsec;
    int pauseThid;
    unsigned char paused;
} PdiSpuClock;

typedef struct PdiSpuAdpcmStream {
    PdiJoinThread thread;
    PdiDoubleBuf doubleBuf;
    signed char curBlock;
    unsigned char bufIdx;
    signed char stopped;
    PdiSpuVolCtrl *volCtrl;
    PdiSpuClock *clock;
    int core;
    int voice;
    PdiRingBuf *ringBuf;
    unsigned char *buf;
    int pitch;
    u_int spuAddrL;
    u_int spuAddrR;
    u_int irqAddrKey;
    int voiceL;
    int voiceR;
    u_int voiceMask;
} PdiSpuAdpcmStream;

typedef struct PdiSpuPcmStream {
    PdiJoinThread thread;
    PdiDoubleBuf doubleBuf;
    signed char stopped;
    PdiSpuVolCtrl *volCtrl;
    PdiSpuClock *clock;
    int dmaCh;
    PdiRingBuf *ringBuf;
    unsigned char *buf;
    int bufSize;
} PdiSpuPcmStream;

/* ords 4..6: stereo volume calculation (ords 7..8 = _retonly) */
extern void pdiSpuVolumeInit(PdiSpuVolume *vol);                                      /* ord 4 */
extern int pdiSpuVolumeGetLeft(const PdiSpuVolume *vol);                              /* ord 5 */
extern int pdiSpuVolumeGetRight(const PdiSpuVolume *vol);                             /* ord 6 */

/* ords 9..14: volume controller callbacks & setters */
extern void pdiSpuVolCtrlApply(PdiSpuVolCtrl *vc);                                    /* ord 9 */
extern void pdiSpuVolCtrlSetMaster(PdiSpuVolCtrl *vc, int value);                     /* ord 10 */
extern void pdiSpuVolCtrlSetLeft(PdiSpuVolCtrl *vc, int value);                       /* ord 11 */
extern void pdiSpuVolCtrlSetRight(PdiSpuVolCtrl *vc, int value);                      /* ord 12 */
extern void pdiSpuVolCtrlSetScale(PdiSpuVolCtrl *vc, int value);                      /* ord 13 */
extern void pdiSpuVolCtrlSetGate(PdiSpuVolCtrl *vc, int value);                       /* ord 14 */

/* ords 15..16: low-level SPU2 timing & address helpers */
extern void pdiSpuWaitSamples(int samples);                                           /* ord 15 */
extern u_int pdiSpuGetAddrSafe(int entry);                                            /* ord 16 */

/* ords 17..23: core IRQ control & batched voice key-on / key-off */
extern void pdiSpuEnableIrq(int core);                                                /* ord 17 */
extern void pdiSpuDisableIrq(int core);                                               /* ord 18 */
extern void pdiSpuKeyOnCore(int core, u_int mask);                                    /* ord 19 */
extern void pdiSpuKeyOffCore(int core, u_int mask);                                   /* ord 20 */
extern void pdiSpuKeyOn(u_int mask0, u_int mask1);                                    /* ord 21 */
extern void pdiSpuKeyOff(u_int mask0, u_int mask1);                                   /* ord 22 */
extern void pdiSpuKeyDelay(void);                                                     /* ord 23 */

/* ords 24..28: DMA channel & IRQ core resource pools */
extern int pdiSpuAllocDmaChannel(int preferred);                                      /* ord 24 */
extern void pdiSpuFreeDmaChannel(int channel);                                        /* ord 25 */
extern int pdiSpuAllocIrqCore(int preferred);                                         /* ord 26 */
extern void pdiSpuFreeIrqCore(int core);                                              /* ord 27 */
extern void pdiSpuSetIrqHandler(int core, void (*handler)(void *), void *arg);        /* ord 28 */

/* ords 29, 30, 32, 35, 38: queued SPU2 voice DMA & ring-buffer streaming
 * (ords 31, 33, 34, 36, 37, 39, 40 = _retonly) */
extern void pdiSpuDmaReqInit(PdiSpuDmaReq *req);                                      /* ord 29 */
extern void pdiSpuDmaEnqueue(PdiSpuDmaReq *req);                                      /* ord 30 */
extern void pdiSpuDmaSync(PdiSpuDmaReq *req);                                         /* ord 32 */
extern void pdiSpuRingStreamRun(PdiSpuRingStream *stream);                            /* ord 35 */
extern void pdiSpuRingStreamThread(void *arg);                                        /* ord 38 */

/* ords 41..51: audio stream playback clock & pause sync */
extern void pdiSpuClockInit(PdiSpuClock *clk);                                        /* ord 41 */
extern void pdiSpuClockSetStep(PdiSpuClock *clk, int stepSamples, int sampleRate);    /* ord 42 */
extern void pdiSpuClockSetLoop(PdiSpuClock *clk, int loopSamples);                    /* ord 43 */
extern void pdiSpuClockSetRange(PdiSpuClock *clk, long long startUsec,
                                long long endUsec);                                   /* ord 44 */
extern int pdiSpuClockTick(PdiSpuClock *clk);                                         /* ord 45 */
extern void pdiSpuClockWaitStart(PdiSpuClock *clk);                                   /* ord 46 */
extern void pdiSpuClockPause(PdiSpuClock *clk);                                       /* ord 47 */
extern void pdiSpuClockResume(PdiSpuClock *clk);                                      /* ord 48 */
extern void pdiSpuClockCheckPause(PdiSpuClock *clk);                                  /* ord 49 */
extern void pdiSpuClockStop(PdiSpuClock *clk);                                        /* ord 50 */
extern void pdiSpuClockDestroy(PdiSpuClock *clk);                                     /* ord 51 */

/* ords 52, 53, 55: SPU2 voice ADPCM stereo streaming (ords 54, 56, 57 = _retonly) */
extern void pdiSpuAdpcmStreamInit(PdiSpuAdpcmStream *stream);                         /* ord 52 */
extern void pdiSpuAdpcmStreamRun(PdiSpuAdpcmStream *stream);                          /* ord 53 */
extern void pdiSpuAdpcmStreamThread(void *arg);                                       /* ord 55 */

/* ords 58, 59, 61: SPU2 block-transfer PCM streaming (ords 60, 62, 63 = _retonly) */
extern void pdiSpuPcmStreamInit(PdiSpuPcmStream *stream);                             /* ord 58 */
extern void pdiSpuPcmStreamRun(PdiSpuPcmStream *stream);                              /* ord 59 */
extern void pdiSpuPcmStreamThread(void *arg);                                         /* ord 61 */

#endif /* IOP_PDISPU2_H */
