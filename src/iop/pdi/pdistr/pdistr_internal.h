#ifndef PDISTR_INTERNAL_H
#define PDISTR_INTERNAL_H

#include "iop/pdistr.h"
#include "iop/pdicdvd.h"
#include "iop/pdispu2.h"

#define PDISTR_VERSION 0x0106

typedef struct PdiAudioStream {
    int format;
    int totalBytes;
    int loopCount;
    int loop;
    long long totalSamples;
    PdiRingBuf ringBuf;
    PdiRingBuf *srcRingBuf;
    PdiSpuClock clock;
    PdiSpuAdpcmStream adpcm;
    PdiSpuPcmStream pcm;
    PdiJoinThread thread;
} PdiAudioStream;

#ifdef VERSION_JP
typedef struct MpegAudioCtx {
    int reserved;
    PdiJoinThread thread;
    PdiAudioStream stream;
    PdiRingBuf *srcRingBuf;
    void *workBuf;
} MpegAudioCtx;
#endif

typedef struct PesHeader {
    u_short packetLen;
    u_char scrambling;
    u_char priority;
    u_char dataAlignment;
    u_char copyright;
    u_char original;
    u_char ptsDtsFlags;
    u_char escrFlag;
    u_char esRateFlag;
    u_char dsmTrickModeFlag;
    u_char additionalCopyInfoFlag;
    u_char crcFlag;
    u_char extensionFlag;
    u_char headerDataLen;
    u_long64 pts;
    u_long64 dts;
    u_long64 escrBase;
    u_short escrExt;
    u_int esRate;
    u_char trickMode;
    u_char additionalCopyInfo;
    u_short prevPesCrc;
    u_short payloadLen;
} PesHeader;

typedef struct MpegDemux {
    PdiRingBuf *srcRingBuf;
    PdiRingBuf *audioRingBuf;
    PdiRingBuf *videoRingBuf;
    int bytesRead;
    u_char bitsLeft;
    u_char bitBuf;
    u_int startCode;
    u_long64 scrBase;
    u_short scrExt;
    u_int muxRate;
    PesHeader pes;
} MpegDemux;

/* bgm.c */
extern void pdiAudioStreamInit(PdiAudioStream *s, PdiRingBuf *src,
                               void *workBuf, int totalBytes);
extern void pdiAudioStreamRun(PdiAudioStream *s);
extern void pdiAudioStreamThread(void *arg);
extern void pdiAudioStreamFinish(PdiAudioStream *s);
extern void pdiBgmRpcThread(void *arg);

/* mpeg.c */
extern int pdiGetFileSize(const char *path);
#ifndef VERSION_JP
extern void pdiMpegInit(void);
#endif
extern void pdiMpegRpcThread(void *arg);

/* demux.c */
extern u_int pdiBitStreamRead(MpegDemux *d, u_int nbits);
extern void pdiBitStreamSkip(MpegDemux *d, int nbits);
extern void pdiBitStreamCopy(PdiRingBuf *dst, MpegDemux *d, int size);
extern u_long64 pdiBitStreamTellBits(MpegDemux *d);
extern u_long64 pdiBitStreamReadTimestamp(MpegDemux *d);
extern int pdiBitStreamRemainBytes(MpegDemux *d, u_long64 startPos, int totalLen);
extern void pdiMpegDemux(PdiRingBuf *videoRb, PdiRingBuf *audioRb,
                         PdiRingBuf *srcRb, int loop, int sectors);

/* mpeg_audio_jp.c */
#ifdef VERSION_JP
extern void pdiMpegAudioThread(void *arg);
#endif

/* video_packet.c */
extern void pdiVideoWritePacket(PdiRingBuf *dst, MpegDemux *d);
extern void pdiVideoWriteEnd(PdiRingBuf *dst);

/* pipe.c */
extern void pdiPipeRpcThread(void *arg);

#endif /* PDISTR_INTERNAL_H */
