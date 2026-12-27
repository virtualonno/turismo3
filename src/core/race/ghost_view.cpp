#include "core/race/ghost_view.h"
#include <string.h>
#include <new>

extern "C" int ghostSlotSize;

GhostViewStorage::GhostViewStorage() {
    memset(channels, 0, sizeof(channels));
    active = 0;
}

GhostViewStorage::~GhostViewStorage() {
}

void GhostViewStorage::initialize(void *memory, unsigned bytes) {
    heap.init(memory, bytes);
    for (int i = 0; i < ChannelCount; ++i) {
        channels[i].stream = heap.allocate(ghostSlotSize, 16);
        channels[i].laps = (GhostLapRecord *)heap.allocate(LapCount * sizeof(GhostLapRecord), 16);
    }
    buffer = heap.allocate(0x20000, 64);
    bytesLeft = heap.largestFreeBlock();
    remaining = heap.allocate(bytesLeft, 16);
}

void closeGhostView(void *view) {
    GhostViewStorage *storage = static_cast<GhostViewStorage *>(view);
    for (int i = 0; i < GhostViewStorage::ChannelCount; ++i) {
        for (int lap = GhostViewStorage::LapCount - 1; lap >= 0; --lap)
            storage->channels[i].laps[lap].frames = 0;
    }
}
