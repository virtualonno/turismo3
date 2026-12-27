#ifndef CORE_SYSTEM_GIF_PACKET_WRITER_H
#define CORE_SYSTEM_GIF_PACKET_WRITER_H

typedef unsigned long u64;

struct GifQword {
    u64 lo;
    u64 hi;
};

/* Builds GIF tags in place. The counters run in quadwords and include the tags. */
struct GifPacketWriter {
    GifQword *base;
    GifQword *tag;
    int nloop;
    int baseQwc;
    int totalQwc;

    void reset(GifQword *buf);
    GifQword *continueFrom(GifPacketWriter *previous);
    void beginPackedTag();
    void beginImageTag(u64 qwc);
    void beginListTag(u64 count, u64 registers, int flags);
    void endPacket();
    int putRegister(u64 reg, u64 value);
    int putPair(u64 lo, u64 hi);
    int position();
    GifQword *end();
};

#endif
