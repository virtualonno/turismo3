#ifndef CORE_RACE_RACE_MODE_HELPERS_H
#define CORE_RACE_RACE_MODE_HELPERS_H

#include "core/race/race_event_queue.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"

struct RaceStateFlags {
    unsigned char pad0000[0x9784];
    int mode;
    unsigned char pad9788[0x9798 - 0x9788];
    int flag;
    unsigned char pad979c[0x97c0 - 0x979c];
    int splitFlag;
};

struct RaceOrgState {
    unsigned char pad00[0x3c];
    RaceStateFlags *state;
    unsigned char pad40[0x70 - 0x40];
    int replayActive;
    unsigned char pad74[0x7c - 0x74];
    int pauseFlag;
    unsigned char pad80[0x84 - 0x80];
    RaceEventQueue eventQueue;
};

struct RaceHeader {
    RaceOrgState *org;
};

struct SolitaireSlot {
    unsigned char pad00[0xc4];
    unsigned char replayBuffer[0x148 - 0xc4];
    unsigned char replayState[0x290 - 0x148];
};

struct ActiveReplaySlot {
    unsigned char pad00[196];
    unsigned char ghost[0x140 - 196];
    int state;
};

#if GT3_REPLAY_FULL_CAR_SETTINGS
// The car a time trial was set up with, which the European replay records.
struct TrialCarSpec {
    unsigned long words[58];
};
struct TrialEquipment {
    int values[8];
};
struct TrialRace {
    unsigned char state[0x218e0];
    TrialCarSpec car;
    TrialEquipment equipment;
    int options[4];
};
#endif

static const int replaySelectOffset = GT3_SOLITAIRE_REPLAY_SELECT_OFFSET;
static const int recordOverlayOffset = GT3_SOLITAIRE_RECORD_OVERLAY_OFFSET;

struct SolitaireRace {
    unsigned char pad00000[0x04];
    RaceOrgState *org;
    unsigned char pad00008[0xc8c0 - 0x00008];
    SolitaireSlot slotA;
    SolitaireSlot slotB;
    unsigned char pad0cde0[replaySelectOffset - 0x0cde0];
    int replaySelect;
    unsigned char padAfterSelect[recordOverlayOffset - replaySelectOffset - 4];
    unsigned char recordOverlay[1];
};

struct SolitaireCar {
    unsigned char pad0000[0x510];
    int started;
    unsigned char pad0514[0x1918 - 0x514];
    int saved;
    unsigned char replayData[1];
};

#endif
