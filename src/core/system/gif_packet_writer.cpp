#include "core/system/gif_packet_writer.h"

void GifPacketWriter::reset(GifQword *buf) {
    base = buf;
    tag = buf;
    nloop = 0;
    baseQwc = 0;
    totalQwc = 0;
}

/* Starts where another writer stopped, counting from the same origin. */
GifQword *GifPacketWriter::continueFrom(GifPacketWriter *previous) {
    GifQword *start = previous->end();
    base = start;
    tag = start;
    nloop = 0;
    baseQwc = previous->baseQwc + previous->totalQwc;
    totalQwc = 0;
    return start;
}

#define WRITE_GIF_QWORD(out, low, high) do { \
        (out)->lo = (low); \
        (out)->hi = (high); \
    } while (0)

void GifPacketWriter::beginPackedTag() {
    tag = tag + nloop;
    nloop = 1;
    totalQwc++;
    WRITE_GIF_QWORD(tag, (u64)1 << 60, 14);
}

void GifPacketWriter::beginImageTag(u64 qwc) {
    tag = tag + nloop;
    nloop = 1;
    totalQwc++;
    tag->lo = (qwc << 47) | ((u64)0x8002 << 45);
    tag->hi = (u64)-2;
}

static inline u64 listTag(u64 count) {
    return (count << 60) | ((u64)0x8000 << 43);
}

/* Opens a REGLIST tag that names count registers. */
void GifPacketWriter::beginListTag(u64 count, u64 registers, int flags) {
    tag = tag + nloop;
    nloop = 1;
    totalQwc++;
    WRITE_GIF_QWORD(tag, (u64)flags | listTag(count), registers);
}

/* Sets the end-of-packet bit of the open tag. */
void GifPacketWriter::endPacket() {
    *(int *)tag |= 0x8000;
}

int GifPacketWriter::putRegister(u64 reg, u64 value) {
    GifQword *out = tag + nloop;
    WRITE_GIF_QWORD(out, value, reg);
    ++nloop;
    ++totalQwc;
    // NLOOP counts the register entries but not the tag itself.
    int *header = (int *)tag;
    *header &= 0xffff8000U;
    *header += nloop - 1;
    return totalQwc - 1;
}

int GifPacketWriter::putPair(u64 lo, u64 hi) {
    GifQword *out = tag + nloop;
    int index = totalQwc;
    out->lo = lo;
    out->hi = hi;
    ++nloop;
    ++totalQwc;
    return index;
}

int GifPacketWriter::position() {
    return baseQwc + totalQwc;
}

GifQword *GifPacketWriter::end() {
    return base + totalQwc;
}
