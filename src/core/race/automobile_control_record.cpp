#ifdef __GNUG__
#pragma implementation "race_input.h"
#endif
#define GT3_AUTOMOBILE_CONTROL_RECORD_OWNER
#include "gt3/compiler.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/ghost_view.h"
#include "core/race/race_entry.h"
#include "core/system/pdistd_heap.h"
#include "core/system/virtual_slot.h"
#include <new>
#include <string.h>
#include "core/system/unit_arena_64.h"
#include "core/system/rtti_runtime.h"

extern unsigned char raceHeapStorage[];

struct GhostFrameBank { unsigned char bytes[32768]; };

extern "C" {
void *pdistdAllocatorAllocate(void *, unsigned, unsigned);
void pdistdAllocatorFree(void *, void *);
void applyByteDelta(GhostBuffer *, unsigned char *);
void applySignedDelta(GhostBuffer *, signed char *);
void applyShortDelta(GhostBuffer *, unsigned short *);
void writeByteDelta(GhostBuffer *, unsigned char *, const unsigned char *);
void writeSignedDelta(GhostBuffer *, signed char *, const signed char *);
void writeShortDelta(GhostBuffer *, short *, const short *);
void loadGhostRecord_forward(void);
void saveGhostStream(const GhostBuffer *, int *);
const unsigned char *loadGhostRecord(GhostRecordSlot *, const unsigned char *);
void saveGhostRecord(const GhostRecordSlot *, int *);
void resetReplayGhostState__FPv(GhostRecordSlot *, void *);

void *allocateGhostInput(unsigned size) {
    return pdistdAllocatorAllocate(raceHeapStorage, size, 16);
}

void freeGhostInput(void *input, unsigned) {
    pdistdAllocatorFree(raceHeapStorage, input);
}
}

AutomobileControlRecord::Recorder::Recorder() {
    stream = 0;
    capacity = 0;
    rewind();
}

AutomobileControlRecord::Recorder::~Recorder() {}

void GhostBuffer::attach(GhostStreamHeader *data, int size) {
    stream = data;
    capacity = size;
    *reinterpret_cast<unsigned char **>(&bits) = reinterpret_cast<unsigned char *>(data + 1);
}

void GhostBuffer::detach() {
    stream = 0;
    capacity = 0;
}

extern "C" void copyGhostStream(GhostBuffer *dst, const GhostBuffer *src) {
    memcpy(dst->stream, src->stream, src->capacity);
}

void GhostBuffer::rewind() {
    bits.reset();
    recording = 0;
    invalid = 0;
    frameCount = 0;
    repeatCount = 0;
    position = 0;
    previous.clear();
    if (!stream)
        invalid = 1;
}

struct GhostInputFrame {
    unsigned char buttons[2];
    signed char gear;
    unsigned char reserved;
    short steering;
    short axes[5];
};

void predictGhostSteering(GhostBuffer *buffer) {
    int value = reinterpret_cast<GhostInputFrame *>(buffer->previous.data)->steering;
    int last = buffer->position;
    buffer->position = value;
    if ((value < 0 ? -value : value) >= 16) {
        value = value * 2 - last;
        if (value > 4096) value = 4096;
        else if (value < -4096) value = -4096;
        reinterpret_cast<GhostInputFrame *>(buffer->previous.data)->steering = value;
    }
}

extern "C" {
int readGhostRun(GhostBuffer *buffer) {
    int bits = 0;
    while (buffer->bits.readBits(1)) ++bits;
    return (int)buffer->bits.readBits(bits) + (1 << bits);
}

// Smallest magnitude of each delta group; group n stores 2n + 1 bits.
int ghostDeltaBase[] = { 0, 2, 10, 42, 170, 682, 2730, 10922 };

int readGhostDelta(GhostBuffer *buffer) {
    int group = buffer->bits.readBits(3);
    int sign = buffer->bits.readBits(1);
    int value = buffer->bits.readBits(group * 2 + 1);
    value += ghostDeltaBase[group];
    return sign ? -value : value;
}
}

void GhostBuffer::read(void *input) {
    GhostStreamHeader *header = stream;
    GhostInput *out = (GhostInput *)input;
    if (!invalid) {
        if ((unsigned)++frameCount >= (unsigned)header->frames) {
            previous.clear();
            invalid = 1;
        } else {
            predictGhostSteering(this);
            if (!repeatCount) {
                int mask = readGhostRun(this) - 1;
                if (mask & 0x100) applyByteDelta(this, previous.data);
                if (mask & 0x80) applyByteDelta(this, previous.data + 1);
                if (mask & 0x10) applySignedDelta(this, (signed char *)previous.data + 2);
                unsigned short *axes = (unsigned short *)previous.data;
                if (mask & 2) applyShortDelta(this, axes + 2);
                if (mask & 1) applyShortDelta(this, axes + 3);
                if (mask & 4) applyShortDelta(this, axes + 4);
                if (mask & 8) applyShortDelta(this, axes + 5);
                if (mask & 0x40) applyShortDelta(this, axes + 6);
                if (mask & 0x20) applyShortDelta(this, axes + 7);
                repeatCount = readGhostRun(this);
            }
            --repeatCount;
        }
    }
    *out = previous;
}

void GhostBuffer::skip(int frames, int relative) {
    GhostInput input;
    if (!relative)
        rewind();
    if (frames <= 0)
        return;
    while (frames) {
        read(&input);
        --frames;
    }
}

void GhostBuffer::writeRun(int length) {
    unsigned long value = (unsigned)length;
    if (length) value = (unsigned)(length - 1);
    unsigned long base = 1;
    int count = 0;
    while (value >= (base << count)) {
        value -= base << count;
        ++count;
    }
    bits.writeBits(-1, count);
    bits.writeBits(0, 1);
    bits.writeBits(value, count);
}

extern "C" void writeGhostDelta(GhostBuffer *buffer, int delta) {
    int negative = 0;
    if (delta < 0) {
        delta = -delta;
        negative = 1;
    }
    int base = 1;
    int count = 1;
    while (delta >= (base << count)) {
        delta -= base << count;
        count += 2;
    }
    buffer->bits.writeBits(count >> 1, 3);
    buffer->bits.writeBits(negative, 1);
    buffer->bits.writeBits(delta, count);
}

void GhostBuffer::update(void *input) {
    GhostInput *in = (GhostInput *)input;
    if (!invalid) {
        predictGhostSteering(this);
        recording = 1;
        int mask = 0;
        if (previous.data[0] != in->data[0]) mask |= 0x100;
        if (previous.data[1] != in->data[1]) mask |= 0x80;
        if ((signed char)previous.data[2] != (signed char)in->data[2]) mask |= 0x10;
        if (((short *)previous.data)[2] != ((short *)in->data)[2]) mask |= 2;
        if (((short *)previous.data)[3] != ((short *)in->data)[3]) mask |= 1;
        if (((short *)previous.data)[4] != ((short *)in->data)[4]) mask |= 4;
        if (((short *)previous.data)[5] != ((short *)in->data)[5]) mask |= 8;
        if (((short *)previous.data)[6] != ((short *)in->data)[6]) mask |= 0x40;
        if (((short *)previous.data)[7] != ((short *)in->data)[7]) mask |= 0x20;
        if (++frameCount == 1 || mask != 0) {
            if (repeatCount != 0) {
                writeRun(repeatCount);
            }
            writeRun(mask + 1);
            if (mask & 0x100) writeByteDelta(this, previous.data, in->data);
            if (mask & 0x80) writeByteDelta(this, previous.data + 1, in->data + 1);
            if (mask & 0x10) writeSignedDelta(this, (signed char *)previous.data + 2, (const signed char *)in->data + 2);
            if (mask & 2) writeShortDelta(this, (short *)previous.data + 2, (const short *)in->data + 2);
            if (mask & 1) writeShortDelta(this, (short *)previous.data + 3, (const short *)in->data + 3);
            if (mask & 4) writeShortDelta(this, (short *)previous.data + 4, (const short *)in->data + 4);
            if (mask & 8) writeShortDelta(this, (short *)previous.data + 5, (const short *)in->data + 5);
            if (mask & 0x40) writeShortDelta(this, (short *)previous.data + 6, (const short *)in->data + 6);
            if (mask & 0x20) writeShortDelta(this, (short *)previous.data + 7, (const short *)in->data + 7);
            if ((unsigned int)(bits.getBytePos() + 64) >= (unsigned int)capacity) {
                finish();
            }
            repeatCount = 0;
        }
        ++repeatCount;
    }
    previous = *in;
}

void GhostBuffer::finish() {
    if (!invalid && recording) {
        writeRun(repeatCount);
        writeRun(1);
        GhostStreamHeader *header = stream;
        header->frames = frameCount;
        header->bytes = bits.getBytePos() + sizeof(GhostStreamHeader);
    }
    invalid = 1;
}

int GhostBuffer::length() const {
    if (stream)
        return stream->frames;
    return 0;
}

extern "C" {
const unsigned char *loadGhostStream(GhostBuffer *buffer, const unsigned char *src) {
    if (!buffer->stream) return src;
    const GhostStreamHeader *header = (const GhostStreamHeader *)src;
    memcpy(buffer->stream, src, header->bytes);
    return src + ((header->bytes + 3) & ~3);
}

void saveGhostStream(const GhostBuffer *buffer, int *offset) {
    if (!buffer) return;
    const GhostStreamHeader *header = buffer->stream;
    if (!header) return;
    memcpy((char *)offset + *offset, header, header->bytes);
    *offset += (header->bytes + 3) & ~3;
}

int alignedGhostSize(const GhostBuffer *buffer) {
    if (!buffer)
        return 0;
    const GhostStreamHeader *stream = buffer->stream;
    if (!stream)
        return 0;
    return (stream->bytes + 3) & ~3;
}

unsigned char *ghostPool = 0;
int ghostSlotSize = 0;
static int ghostSlotCount = 0;

void allocateGhostPool(int size, int count) {
    ghostPool = (unsigned char *)pdistd::malloc(size * count);
    ghostSlotSize = size;
    ghostSlotCount = count;
#if GT3_REPLAY_FULL_CAR_SETTINGS
    memset(ghostPool, 0, size * count);
#endif
}

void releaseGhostPool() {
    pdistd::free(ghostPool);
    ghostPool = 0;
    ghostSlotSize = 0;
    ghostSlotCount = 0;
}
}

unsigned char *ghostSlotMemoryAt(unsigned int slot) {
    unsigned int offset = ghostSlotSize * slot;
    return ghostPool + offset;
}

extern "C" unsigned char *ghostBufferPage(unsigned slot, int page) {
    return ghostSlotMemoryAt(slot) + page * 32768;
}

void copyGhostSlot(unsigned dest, unsigned source) {
    void *out = ghostSlotMemoryAt(dest);
    const void *in = ghostSlotMemoryAt(source);
    memcpy(out, in, ghostSlotSize);
}

extern "C" {
void *allocateReplaySlot(unsigned size) {
    return pdistdAllocatorAllocate(raceHeapStorage, size, 16);
}

void freeReplaySlot(void *slot, unsigned) {
    pdistdAllocatorFree(raceHeapStorage, slot);
}
}

AutomobileControlRecord::Manager::Manager() {
    locked = 0;
    initialized = 0;
    recordHeader = 0;
    recordIndex = 0;
    recordCount = 0;
}

AutomobileControlRecord::Manager::~Manager() {}

void resetReplaySlot(GhostRecordSlot *slot, int index);

extern "C" {
void attachGhostSlot(GhostRecordSlot *slot, unsigned index) {
    resetReplayGhostState__FPv(slot, ghostSlotMemoryAt(index));
}

void resetReplayGhostState__FPv(GhostRecordSlot *slot, void *memory) {
    slot->recordBase = static_cast<unsigned char *>(memory);
    if (!slot->initialized)
        slot->buffer.attach((GhostStreamHeader *)memory, ghostSlotSize - 8);
    else
        resetReplaySlot(slot, 0);
}
}

void resetReplaySlot(GhostRecordSlot *slot, int index) {
    unsigned char *base = slot->recordBase;
    unsigned char *record = base + (index << 15);
    slot->recordHeader = (GhostRecordHeader *)record;
    slot->buffer.attach((GhostStreamHeader *)(record + sizeof(GhostLapRecord)), 25848);
}

void advanceReplaySlot(GhostRecordSlot *slot) {
    if (slot->initialized != 1) return;
    slot->buffer.finish();
    if (!slot->locked) {
        int count = slot->recordCount;
        if (++count == 4) {
            for (int i = 0; i < 3; ++i) {
                GhostFrameBank *frames = (GhostFrameBank *)slot->recordHeader;
                frames[i] = frames[i + 1];
            }
            count = 4;
        }
        slot->recordCount = count;
    }
    int index = slot->recordIndex;
    if (++index == 4) index = 3;
    slot->recordIndex = index;
    resetReplaySlot(slot, index);
}

GhostRecordHeader *GhostRecordSlot::header() {
    if (!initialized) {
        return 0;
    }
    return recordHeader;
}

extern "C" void copyGhostRecord(GhostRecordSlot *dst, GhostRecordSlot *src) {
    if (!dst->initialized && !src->initialized)
        copyGhostStream(&dst->buffer, &src->buffer);
}

void copyGhostFrames(GhostRecordSlot *out, GhostRecordSlot *in) {
    if (out->initialized && in->initialized)
        *(GhostFrameBank *)out->recordHeader = *(GhostFrameBank *)in->recordHeader;
}

void resetGhostRecordSlot(unsigned int slotPtr) {
    GhostRecordSlot *slot = (GhostRecordSlot *)slotPtr;
    if (slot->initialized == 1) {
        slot->recordIndex = 0;
        slot->recordCount = 0;
        resetReplaySlot(slot, 0);
    }
    slot->buffer.rewind();
}

void *saveSolitaireReplayBuffer(void *buffer, void *source, int all) {
    GhostRecordSlot *slot = (GhostRecordSlot *)buffer;
    const unsigned char *src = (const unsigned char *)source;
    int count = *(const int *)src;
    src += 4;
    if (!count) {
        slot->initialized = 0;
        return (void *)loadGhostStream(&slot->buffer, src);
    }
    if (all) {
        slot->initialized = 1;
        for (int i = 0; i < count; ++i) {
            resetReplaySlot(slot, i);
            src = loadGhostRecord(slot, src);
        }
    } else {
        slot->initialized = 2;
        resetReplaySlot(slot, 0);
        src = loadGhostRecord(slot, src);
    }
    return (void *)src;
}

static void *(*const copyRecord)(void *, const void *, unsigned int) = memcpy;

extern "C" const unsigned char *loadGhostRecord(GhostRecordSlot *slot, const unsigned char *src) {
    copyRecord(slot->recordHeader, src, sizeof(GhostLapRecord));
    return loadGhostStream(&slot->buffer, src + sizeof(GhostLapRecord));
}

static inline int replayRecordCount(GhostRecordSlot *slot) {
    return slot->recordCount;
}

void loadSolitaireReplayBuffer(void *buffer, const void *dest, int) {
    GhostRecordSlot *slot = (GhostRecordSlot *)buffer;
    int *offset = (int *)dest;
    int *count = (int *)((char *)dest + *offset);
    int mode = slot->initialized;
    *offset += 4;
    switch (mode) {
    case 0:
        *count = 0;
        saveGhostStream(&slot->buffer, offset);
        break;
    case 1:
        *count = replayRecordCount(slot);
        for (int i = 0; i < replayRecordCount(slot); ++i) {
            resetReplaySlot(slot, i);
            saveGhostRecord(slot, offset);
        }
        break;
    case 2:
        *count = 1;
        saveGhostRecord(slot, offset);
        break;
    }
}

extern "C" void saveGhostRecord(const GhostRecordSlot *slot, int *offset) {
    copyRecord((char *)offset + *offset, slot->recordHeader, sizeof(GhostLapRecord));
    *offset += sizeof(GhostLapRecord);
    saveGhostStream(&slot->buffer, offset);
}

int resetSolitaireReplayBuffer(void *buffer, int) {
    GhostRecordSlot *slot = (GhostRecordSlot *)buffer;
    int size = 4;
    switch (slot->initialized) {
    case 0:
        size += alignedGhostSize(&slot->buffer);
        break;
    case 1:
        for (int i = 0; i < replayRecordCount(slot); ++i) {
            resetReplaySlot(slot, i);
            size += 6912;
            size += alignedGhostSize(&slot->buffer);
        }
        break;
    case 2:
        size += 6912 + alignedGhostSize(&slot->buffer);
        break;
    }
    return size;
}

ee_u64 hasGhostRecordData(unsigned int streamPtr) {
    return *reinterpret_cast<unsigned char * const *>(streamPtr) != 0;
}

extern "C" {
void applyByteDelta(GhostBuffer *src, unsigned char *value) {
    *value += readGhostDelta(src);
}

void applySignedDelta(GhostBuffer *src, signed char *value) {
    *value += readGhostDelta(src);
}

void applyShortDelta(GhostBuffer *src, unsigned short *value) {
    *value += readGhostDelta(src);
}

void writeByteDelta(GhostBuffer *buffer, unsigned char *old, const unsigned char *value) {
    writeGhostDelta(buffer, *value - *old);
    *old = *value;
}

void writeSignedDelta(GhostBuffer *buffer, signed char *old, const signed char *value) {
    writeGhostDelta(buffer, *value - *old);
    *old = *value;
}

void writeShortDelta(GhostBuffer *buffer, short *old, const short *value) {
    writeGhostDelta(buffer, *value - *old);
    *old = *value;
}

int ghostSlotBytes() {
    return ghostSlotSize;
}
}

int GhostRecordSlot::length() const {
    return buffer.length();
}

int ghostSlotFrameCount(unsigned int slot) {
    return ((GhostRecordSlot *)slot)->buffer.frameCount;
}

int ghostSlotIsInvalid(unsigned int slot) {
    return ((GhostRecordSlot *)slot)->buffer.invalid;
}

void GhostRecordSlot::finish() {
    buffer.finish();
}

void GhostRecordSlot::update(void *input) {
    buffer.update(input);
}

void GhostRecordSlot::skip(int frames, int relative) {
    buffer.skip(frames, relative);
}

void GhostRecordSlot::read(void *input) {
    buffer.read(input);
}

ee_u64 controlRecordCursor(unsigned int slotPtr) {
    return reinterpret_cast<const GhostRecordSlot *>(slotPtr)->initialized;
}

void setControlRecordCursor(unsigned int slotPtr, unsigned int mode) {
    reinterpret_cast<GhostRecordSlot *>(slotPtr)->initialized = mode;
}

int derefIntWordTwo(const int *w) {
    return *w;
}

void setControlRecordHead(unsigned int slotPtr, unsigned int value) {
    reinterpret_cast<GhostRecordSlot *>(slotPtr)->locked = value;
}
