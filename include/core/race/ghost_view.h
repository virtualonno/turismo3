#ifndef GT3_CORE_RACE_GHOST_VIEW_H
#define GT3_CORE_RACE_GHOST_VIEW_H

#include "core/system/pdistd_allocator.h"

struct GhostLapRecord {
    unsigned int header[2];
    int frames;
    unsigned char data[6912 - 12];
};

// The streams and lap records of the two ghosts on screen, taken from one heap.
struct GhostViewStorage {
    enum { ChannelCount = 2, LapCount = 40 };
    struct Channel {
        void *stream;
        GhostLapRecord *laps;
    };

    pdistd::Allocator heap;
    Channel channels[ChannelCount];
    int active;
    void *buffer;
    void *remaining;
    unsigned bytesLeft;

    GhostViewStorage();
    ~GhostViewStorage();
    // Start-up constructs the shared view in its own storage.
    static void *operator new(unsigned int, GhostViewStorage &storage) { return &storage; }
    void initialize(void *memory, unsigned bytes);
};

#endif
