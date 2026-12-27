#ifndef CORE_RACE_RACE_INPUT_H
#define CORE_RACE_RACE_INPUT_H

#ifdef __GNUG__
#pragma interface "race_input.h"
#endif

#include "core/system/bit_stream_buffer.h"
#include "core/system/control.h"

struct GhostRecordHeader {
    unsigned int pad[4];
    unsigned int bestTime;
};

struct GhostStreamHeader {
    int frames;
    int bytes;
};

struct GhostInput {
    unsigned char data[16];
    void clear();
};

extern "C" {
void freeGhostInput(void *, unsigned);
void freeReplaySlot(void *, unsigned);
}

struct GhostBuffer {
    BitStreamBuffer bits;
#ifdef CORE_RACE_DYNAMICS_CONDUCTOR_H
    int position;
    GhostInput previous;
    int invalid;
    int recording;
    int frameCount;
    int repeatCount;
#else
    int state[9];
#endif
    GhostStreamHeader *stream;
    int capacity;

#ifndef GT3_AUTOMOBILE_CONTROL_RECORD_OWNER
    GhostBuffer();
#endif
    void attach(GhostStreamHeader *data, int size);
    void detach();
    void rewind();
    int length() const;
    void read(void *input);
    void skip(int frames, int relative);
    void writeRun(int length);
    void update(void *input);
    void finish();
#ifdef GT3_AUTOMOBILE_CONTROL_RECORD_OWNER
    const unsigned int *vptr;
#else
    virtual ~GhostBuffer();
    void operator delete(void *p) { freeGhostInput(p, 68); }
#endif
};

struct GhostRecordSlot {
    unsigned int field0;
    int initialized;
    GhostBuffer buffer;
    unsigned char *recordBase;
    GhostRecordHeader *recordHeader;
    int recordIndex;
    int recordCount;

#ifndef GT3_AUTOMOBILE_CONTROL_RECORD_OWNER
    GhostRecordSlot();
#endif
    int length() const;
    void finish();
    void update(void *input);
    void skip(int frames, int relative);
    void read(void *input);
    GhostRecordHeader *header();
    void copyFrom(GhostRecordSlot *other);
#ifdef GT3_AUTOMOBILE_CONTROL_RECORD_OWNER
    const unsigned int *vptr;
#else
    virtual ~GhostRecordSlot();
    void operator delete(void *p) { freeReplaySlot(p, 96); }
#endif
};

#ifdef GT3_AUTOMOBILE_CONTROL_RECORD_OWNER
namespace AutomobileControlRecord {
struct Recorder {
    BitStreamBuffer bits;
    int state[9];
    GhostStreamHeader *stream;
    int capacity;

    void operator delete(void *p);
    Recorder() __asm__("__11GhostBuffer");
    virtual ~Recorder() __asm__("_$_11GhostBuffer");
    void rewind() __asm__("rewind__11GhostBuffer");
    static int isInvalid(unsigned int buffer) __asm__("ghostBufferIsInvalid__FUi");
    static int frameCount(unsigned int buffer) __asm__("ghostBufferFrameCount__FUi");
};

inline int Recorder::isInvalid(unsigned int buffer) {
    return reinterpret_cast<GhostBuffer *>(buffer)->invalid;
}

inline int Recorder::frameCount(unsigned int buffer) {
    return reinterpret_cast<GhostBuffer *>(buffer)->frameCount;
}

struct Manager {
    unsigned int field0;
    int initialized;
    Recorder buffer;
    unsigned char *recordBase;
    GhostRecordHeader *recordHeader;
    int recordIndex;
    int recordCount;

    void operator delete(void *p);
    Manager() __asm__("__15GhostRecordSlot");
    virtual ~Manager() __asm__("_$_15GhostRecordSlot");
};
}

#ifdef __GNUG__
#pragma interface "race_input_inlines.h"
#endif

inline void AutomobileControlRecord::Recorder::operator delete(void *p) {
    freeGhostInput(p, 68);
}

inline void AutomobileControlRecord::Manager::operator delete(void *p) {
    freeReplaySlot(p, 96);
}
#else
// A driver's controls together with the recording they write or replay.
struct RaceInputHeader : Control {
    GhostRecordSlot replay;
    int input[9];

    RaceInputHeader();
    RaceInputHeader(int mode);
    virtual ~RaceInputHeader();
};

// Stands in for an entry that has no controls of its own.
extern RaceInputHeader defaultRaceInput;
#endif

#endif
