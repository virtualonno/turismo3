#include "pdi/pdistr/pdistr_internal.h"

void pdiVideoWritePacket(PdiRingBuf *dst, MpegDemux *d) {
    int len = pdiBitStreamRead(d, 16);

    pdiRingBufPutU8(dst, 0x00);
    pdiRingBufPutU8(dst, 0x00);
    pdiRingBufPutU8(dst, 0x01);
    pdiRingBufPutU8(dst, 0xe0);
    pdiRingBufPutU8(dst, len >> 8);
    pdiRingBufPutU8(dst, len);
    pdiBitStreamCopy(dst, d, len);
    pdiRingBufWrite(dst, 4090 - len, NULL);
}

void pdiVideoWriteEnd(PdiRingBuf *dst) {
    pdiRingBufPutU8(dst, 0x00);
    pdiRingBufPutU8(dst, 0x00);
    pdiRingBufPutU8(dst, 0x01);
    pdiRingBufPutU8(dst, 0xb9);
    pdiRingBufPutU8(dst, 0x00);
    pdiRingBufPutU8(dst, 0x00);
    pdiRingBufWrite(dst, 4090, NULL);
}
