#ifndef CORE_RACE_RACE_MODE_SETUP_H
#define CORE_RACE_RACE_MODE_SETUP_H

#include "core/system/virtual_slot.h"
#include "gt3/edition_manifest.h"

class RaceOrganization;
void race_basic_set_pause_obj(void *, unsigned char *);
void race_basic_set_result_obj(void *, unsigned char *);

struct ModeReplayPauseView {
    void attach(RaceOrganization *) __asm__("attach__11ReplayPauseP16RaceOrganization");
};

struct ModeOrganization {
    unsigned char header[84];
    int time;
    unsigned char state[24];
    int playback;
};

// US and EU insert a virtual slot before playReplay and prepare, shifting them by +1 from JP.
enum {
    slotPlayReplay = GT3_SOLITAIRE_PLAY_REPLAY_SLOT,
    slotPrepare = GT3_SOLITAIRE_PREPARE_SLOT
};

struct SolitaireDispatch {
    const VirtualSlot *vtable;
    void prepareReplay(void *file) {
        const VirtualSlot &slot = vtable[20];
        reinterpret_cast<void (*)(void *, void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, file);
    }
    void saveReplay(void *file) {
        const VirtualSlot &slot = vtable[21];
        reinterpret_cast<void (*)(void *, void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, file);
    }
    void playReplay() {
        const VirtualSlot &slot = vtable[slotPlayReplay];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    void prepare() {
        const VirtualSlot &slot = vtable[slotPrepare];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

struct SolitaireSession : SolitaireDispatch {
    ModeOrganization *organization;
    unsigned char data[0x9784 - 8];
    int mode;
    unsigned char modePad[0xcb50 - 0x9788];
    unsigned char replayEntry[GT3_SOLITAIRE_REPLAY_SELECT_OFFSET - 0xcb50];
    int replaySelected;
    unsigned char replayTail[68 - 4];
    int replayOption;
};

static inline void useReplayPause(unsigned char *race, unsigned char *pause, void *organization) {
    reinterpret_cast<ModeReplayPauseView *>(pause)->attach(reinterpret_cast<RaceOrganization *>(organization));
    race_basic_set_pause_obj(race, pause);
    race_basic_set_result_obj(race, 0);
}

#endif
