#include "pdi/pdistr/pdistr_internal.h"

u_int pdiBitStreamRead(MpegDemux *d, u_int nbits) {
    int bytesRead = d->bytesRead;
    u_int bitsLeft = d->bitsLeft;
    u_int bitBuf = d->bitBuf;
    u_int val = 0;

    while (nbits != 0) {
        u_int take;
        if (bitsLeft == 0) {
            bitBuf = pdiRingBufGetU8Raw(d->srcRingBuf);
            bytesRead++;
            bitsLeft = 8;
        }
        take = nbits;
        if (nbits >= bitsLeft) {
            take = bitsLeft;
        }
        nbits -= take;
        bitsLeft -= take;
        bitBuf <<= take;
        val <<= take;
        val |= bitBuf >> 8;
    }

    d->bytesRead = bytesRead;
    d->bitsLeft = bitsLeft;
    d->bitBuf = bitBuf;
    return val;
}

void pdiBitStreamSkip(MpegDemux *d, int nbits) {
    int bytesRead = d->bytesRead;
    u_int bitsLeft = d->bitsLeft;
    u_int bitBuf = d->bitBuf;

    if (bitsLeft >= (u_int)nbits) {
        bitsLeft -= nbits;
        bitBuf <<= nbits;
    } else {
        int nbytes;
        nbits -= bitsLeft;
        bitsLeft = 0;
        nbytes = nbits >> 3;
        if (nbytes != 0) {
            bytesRead += nbytes;
            pdiRingBufRead(d->srcRingBuf, nbytes, NULL);
            nbits -= nbytes << 3;
        }
        if (nbits != 0) {
            bytesRead++;
            bitBuf = pdiRingBufGetU8Raw(d->srcRingBuf) << nbits;
            bitsLeft = 8 - nbits;
        }
    }

    d->bytesRead = bytesRead;
    d->bitsLeft = bitsLeft;
    d->bitBuf = bitBuf;
}

void pdiBitStreamCopy(PdiRingBuf *dst, MpegDemux *d, int size) {
    d->bytesRead += size;
    pdiRingBufCopy(dst, d->srcRingBuf, size);
}

u_long64 pdiBitStreamTellBits(MpegDemux *d) {
    u_int bits = d->bitsLeft;

    return ((u_long64)(u_int)d->bytesRead << 3) | (u_long64)bits;
}

u_long64 pdiBitStreamReadTimestamp(MpegDemux *d) {
    u_long64 hi = pdiBitStreamRead(d, 3);
    u_long64 mid;
    u_long64 lo;

    pdiBitStreamSkip(d, 1);
    mid = pdiBitStreamRead(d, 15);
    pdiBitStreamSkip(d, 1);
    lo = pdiBitStreamRead(d, 15);
    pdiBitStreamSkip(d, 1);
    return (hi << 30) | (mid << 15) | lo;
}

int pdiBitStreamRemainBytes(MpegDemux *d, u_long64 startPos, int totalLen) {
    return totalLen - (int)((pdiBitStreamTellBits(d) - startPos) >> 3);
}

static inline u_int demuxGetStartCode(MpegDemux *d) {
    return d->startCode;
}

static inline int demuxParsePesPacket(MpegDemux *d, PesHeader *pes) {
    u_int code = demuxGetStartCode(d);

    if ((code >> 8) != 1) {
        return 0;
    }

    switch (code) {
    case 0x000001b9:
    case 0x000001ba:
        return 0;
    case 0x000001bc:
    case 0x000001be:
    case 0x000001bf:
    case 0x000001f0:
    case 0x000001f1:
    case 0x000001f2:
    case 0x000001f3:
    case 0x000001f4:
    case 0x000001f5:
    case 0x000001f6:
    case 0x000001f7:
    case 0x000001f8:
    case 0x000001f9:
    case 0x000001ff:
    default:
        pdiBitStreamSkip(d, pdiBitStreamRead(d, 16) << 3);
        return 1;
    case 0x000001bd: {
        u_long64 pesStart;
        u_int subHeader;

        d->pes.packetLen = pdiBitStreamRead(d, 16);
        pesStart = pdiBitStreamTellBits(d);
        if (pdiBitStreamRead(d, 2) == 2) {
            u_long64 hdrStart;

            pes->scrambling = pdiBitStreamRead(d, 2);
            pes->priority = pdiBitStreamRead(d, 1);
            pes->dataAlignment = pdiBitStreamRead(d, 1);
            pes->copyright = pdiBitStreamRead(d, 1);
            pes->original = pdiBitStreamRead(d, 1);
            pes->ptsDtsFlags = pdiBitStreamRead(d, 2);
            pes->escrFlag = pdiBitStreamRead(d, 1);
            pes->esRateFlag = pdiBitStreamRead(d, 1);
            pes->dsmTrickModeFlag = pdiBitStreamRead(d, 1);
            pes->additionalCopyInfoFlag = pdiBitStreamRead(d, 1);
            pes->crcFlag = pdiBitStreamRead(d, 1);
            pes->extensionFlag = pdiBitStreamRead(d, 1);
            pes->headerDataLen = pdiBitStreamRead(d, 8);
            hdrStart = pdiBitStreamTellBits(d);

            if ((pes->ptsDtsFlags & 2) != 0) {
                pdiBitStreamSkip(d, 4);
                pes->pts = pdiBitStreamReadTimestamp(d);
                if ((pes->ptsDtsFlags & 1) != 0) {
                    pdiBitStreamSkip(d, 4);
                    pes->dts = pdiBitStreamReadTimestamp(d);
                }
            }
            if (pes->escrFlag != 0) {
                pdiBitStreamSkip(d, 2);
                pes->escrBase = pdiBitStreamReadTimestamp(d);
                pes->escrExt = pdiBitStreamRead(d, 9);
                pdiBitStreamSkip(d, 1);
            }
            if (pes->esRateFlag != 0) {
                pdiBitStreamSkip(d, 1);
                pes->esRate = pdiBitStreamRead(d, 22);
                pdiBitStreamSkip(d, 1);
            }
            if (pes->dsmTrickModeFlag != 0) {
                pes->trickMode = pdiBitStreamRead(d, 8);
            }
            if (pes->additionalCopyInfoFlag != 0) {
                pdiBitStreamSkip(d, 1);
                pes->additionalCopyInfo = pdiBitStreamRead(d, 7);
            }
            if (pes->crcFlag != 0) {
                pes->prevPesCrc = pdiBitStreamRead(d, 16);
            }

            pdiBitStreamSkip(d, pdiBitStreamRemainBytes(d, hdrStart, pes->headerDataLen) << 3);
            pes->payloadLen = pdiBitStreamRemainBytes(d, pesStart, d->pes.packetLen);
        }

        subHeader = pdiBitStreamRead(d, 32);
        if ((subHeader == 0xffa00000U || subHeader == 0xffa10000U) && d->audioRingBuf != NULL) {
            pdiBitStreamCopy(d->audioRingBuf, d, d->pes.payloadLen - 4);
        } else {
            pdiBitStreamSkip(d, (pes->payloadLen << 3) - 32);
        }
        return 1;
    }
    case 0x000001e0:
        pdiVideoWritePacket(d->videoRingBuf, d);
        return 1;
    }
}

static inline int demuxParsePack(MpegDemux *d, PesHeader *pes) {
    switch (d->startCode) {
    case 0x000001ba:
        if (pdiBitStreamRead(d, 2) != 1) {
            return 0;
        }
        d->scrBase = pdiBitStreamReadTimestamp(d);
        d->scrExt = pdiBitStreamRead(d, 9);
        pdiBitStreamSkip(d, 1);
        d->muxRate = pdiBitStreamRead(d, 22);
        pdiBitStreamSkip(d, 7);
        pdiBitStreamSkip(d, pdiBitStreamRead(d, 3) << 3);

        d->startCode = pdiBitStreamRead(d, 32);
        if (d->startCode == 0x000001bb) {
            pdiBitStreamSkip(d, pdiBitStreamRead(d, 16) << 3);
            d->startCode = pdiBitStreamRead(d, 32);
        }

        while (demuxParsePesPacket(d, pes)) {
            d->startCode = pdiBitStreamRead(d, 32);
        }
        return 1;
    case 0x000001b9:
        pdiVideoWriteEnd(d->videoRingBuf);
        return 0;
    default:
        return 0;
    }
}

void pdiMpegDemux(PdiRingBuf *videoRb, PdiRingBuf *audioRb, PdiRingBuf *srcRb,
                  int loop, int sectors) {
    MpegDemux demux;
    MpegDemux *d = &demux;

    d->srcRingBuf = srcRb;
    d->audioRingBuf = audioRb;
    d->videoRingBuf = videoRb;

    srcRb->hasReadJmp = 1;
    if (setjmp(srcRb->readJmp) == 0) {
        PesHeader *pes = &d->pes;
        for (;;) {
            d->bytesRead = 0;
            d->bitsLeft = 0;
            d->bitBuf = 0;
            d->startCode = pdiBitStreamRead(d, 32);
            while (demuxParsePack(d, pes)) {
            }
            if (loop == 0) {
                break;
            }
            {
                u_int pos = pdiBitStreamTellBits(d) >> 3;
                pdiRingBufRead(srcRb, (sectors << 11) - pos, NULL);
            }
        }
        pdiRingBufSetEof(srcRb);
        if (audioRb != NULL) {
            pdiRingBufSetEof(audioRb);
        }
        pdiRingBufSetEof(videoRb);
    } else {
        if (audioRb != NULL) {
            pdiRingBufAbort(audioRb);
        }
        pdiRingBufAbort(videoRb);
    }
}
