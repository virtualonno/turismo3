#ifndef GT3_CORE_RACE_SOLITAIRE_STATE_H
#define GT3_CORE_RACE_SOLITAIRE_STATE_H

#include "core/race/race_input.h"
#include "core/race/replay_car_record.h"
#include "core/system/virtual_slot.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"

struct GhostEntry;

// Counters a race mode exposes to its display.
struct SolitaireReport {
    int reserved[7];
    int liveBest;
    int reservedBest;
    int replayBest;
    int markerCount;
};

struct SolitaireHooks {
    const VirtualSlot *vtable;
    SolitaireReport *report() {
        const VirtualSlot &slot = vtable[5];
        return reinterpret_cast<SolitaireReport *(*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    void prepare() {
        const VirtualSlot &slot = vtable[GT3_SOLITAIRE_PREPARE_SLOT];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

struct SolitaireRoster {
    int reserved[2];
    ReplayCarRecord **cars;

    ReplayCarRecord *at(unsigned int index) const { return cars[index]; }
};

struct SolitaireOrganization {
    unsigned char reserved[24];
    SolitaireRoster *roster;
    int reservedRoster;
    unsigned long carKey;

    ReplayCarRecord *entryAt(int index) const { return roster->at(index); }
};

struct SolitaireConductorState {
    unsigned char state[58280];
};

struct SolitaireConductor : SolitaireConductorState {
    virtual void reserved0();
    virtual void reserved1();
    virtual void reserved2();
    virtual void reserved3();
    virtual void reserved4();
#if GT3_MULTIPLAYER_CONDUCTOR
    virtual void reserved5();
#endif
    virtual int finished();
    virtual void reserved7();
    virtual void reserved8();
    virtual void reserved9();
    virtual void reserved10();
    virtual void reserved11();
    virtual void reserved12();
    virtual void reserved13();
    virtual void reserved14();
    virtual void reserved15();
    virtual void reserved16();
    virtual void reserved17();
    virtual void reserved18();
    virtual void reserved19();
    virtual void reserved20();
    virtual void reserved21();
    virtual void reserved22();
    virtual void reserved23();
    virtual void reserved24();
    virtual void reserved25();
    virtual void reserved26();
    virtual void reserved27();
    virtual void reserved28();
    virtual int markerCount();
};

// Memory behind the two recorded laps a solitaire race replays.
struct SolitaireGhostStorage {
    unsigned int heap[6];
    struct Channel {
        void *stream;
        void *laps;
    } channels[2];
    int active;
    void *buffer;
    void *remaining;
    unsigned int bytesLeft;
};

// What a race keeps of a car so it can put those settings on another one.
struct SolitaireCarSettings {
    ReplayEquipmentRecord equipment;
    EngineCondition condition;
    int automatic;
    int tireGrade;
    int ghostOption;
    int human;
};

struct SolitaireGhost {
    Control control;
    GhostRecordSlot recordData;
    GhostRecordSlot *bestRecord;
    GhostRecordSlot *activeRecord;
    int recordState;
    int locked;
    unsigned char lockTail[8];
    int enabled;
    int activeFlag;
    int reservedLap;

    GhostEntry *entry() { return reinterpret_cast<GhostEntry *>(this); }
};

struct SolitaireSessionState : SolitaireHooks {
    SolitaireOrganization *organization;
    SolitaireConductor *conductor;
    unsigned char display[0x9784 - 12];
    int mode;
    unsigned char scene[0xc8c0 - 0x9788];
    SolitaireGhost liveGhosts[2];
    SolitaireGhost replayGhosts[2];
    unsigned char records[GT3_SOLITAIRE_RECORDS_END - 0xcde0];
#if GT3_REPLAY_FULL_CAR_SETTINGS
    SolitaireCarSettings playerCar;
    SolitaireCarSettings replayCar;
#else
    int ghostAutomatic; // unused in the Japanese release
#endif
    unsigned char overlay[196];
    int replaySelected;
    SolitaireGhostStorage storage;
    void *memory;
    unsigned int memoryBytes;

    // Later releases replay the ghost with the transmission it was driven with; Europe keeps the whole car.
    void rememberDriver() {
#if GT3_REPLAY_FULL_CAR_SETTINGS
        if (organization) {
            const ReplayCarRecord *car = organization->entryAt(0);
            replayCar.equipment = car->setup.equipment;
            replayCar.condition = car->engineCondition();
            replayCar.automatic = car->isAutomatic();
            replayCar.tireGrade = car->fittedTireGrade();
            replayCar.ghostOption = car->hasGhostOption();
            replayCar.human = car->isHuman();
        }
#elif GT3_REPLAY_GHOST_TRANSMISSION
        if (organization)
            ghostAutomatic = organization->entryAt(0)->isAutomatic();
#endif
    }

#if GT3_REPLAY_FULL_CAR_SETTINGS
    void applyReplayedCarSettings() __asm__("applyReplayedCarSettings__13RaceSolitaire");
    void restoreDriverCarSettings() __asm__("restoreDriverCarSettings__13RaceSolitaire");
#endif
};

#endif
