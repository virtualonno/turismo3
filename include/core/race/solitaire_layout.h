#ifndef GT3_CORE_RACE_SOLITAIRE_LAYOUT_H
#define GT3_CORE_RACE_SOLITAIRE_LAYOUT_H

#ifdef __GNUG__
#pragma interface
#endif

#include "gt3/edition_manifest.h"

// Where a solitaire race keeps its status word. The members before it differ in
// size between the releases.
enum { solitaireStatusOffset = GT3_SOLITAIRE_STATUS_OFFSET };

#ifdef RACE_SOLITAIRE_OWNER
#include "gt3/edition.h"
#include "game/RaceSolitaireInformation.h"

struct SolitaireState {
    unsigned char reserved[solitaireStatusOffset];
    int status;
    unsigned char data[68];
    float time;
    void setStatus(int value);
    void setTime(float value);
};

struct RaceOverlayCounter {
    unsigned char base[0x21ba0];
    int count;
};

struct RaceOverlayState {
    unsigned char base[0x217a4];
    int state;
};

struct SolitaireRaceFlag {
    unsigned char base[0x1b778];
    int flag;
};

extern "C" {
void __rtti_si(void *, const char *, void *);
void *raceBasicTypeInfo() __asm__("__tf9RaceBasic");
void *raceInformationTypeInfo() __asm__("__tf15RaceInformation");
void *raceEntryPs2TypeInfo() __asm__("__tf12RaceEntryPS2");
extern int raceBasicTypeInfoObj[3] __asm__("__ti9RaceBasic");
extern int raceInformationTypeInfoObj[2] __asm__("__ti15RaceInformation");
extern int raceEntryPs2TypeInfoObj[3] __asm__("__ti12RaceEntryPS2");
extern int raceSolitaireTypeInfoObj[3] __asm__("__ti13RaceSolitaire");
extern int raceSolitaireInfoTypeInfoObj[3] __asm__("__ti24RaceSolitaireInformation");
extern int raceSolitaireEntryTypeInfoObj[3] __asm__("__ti18RaceSolitaireEntry");
extern const char solitaireEntryDispatchBytes[] __asm__("solitaireEntryDispatch");
}

static inline const char *raceSolitaireTypeName() { return solitaireEntryDispatchBytes + 0x30; }
static inline const char *raceSolitaireInfoTypeName() { return solitaireEntryDispatchBytes + 0x40; }
static inline const char *raceSolitaireEntryTypeName() { return solitaireEntryDispatchBytes + 0x60; }

struct RaceSolitaireDeferred {
    static void *entryTypeInfo() __asm__("__tf18RaceSolitaireEntry");
    static void *infoTypeInfo() __asm__("__tf24RaceSolitaireInformation");
    static void *modeTypeInfo() __asm__("__tf13RaceSolitaire");
};

inline void *RaceSolitaireDeferred::entryTypeInfo() {
    if (!raceSolitaireEntryTypeInfoObj[0]) {
        raceEntryPs2TypeInfo();
        __rtti_si(raceSolitaireEntryTypeInfoObj, raceSolitaireEntryTypeName(), raceEntryPs2TypeInfoObj);
    }
    return raceSolitaireEntryTypeInfoObj;
}

inline void *RaceSolitaireDeferred::infoTypeInfo() {
    if (!raceSolitaireInfoTypeInfoObj[0]) {
        raceInformationTypeInfo();
        __rtti_si(raceSolitaireInfoTypeInfoObj, raceSolitaireInfoTypeName(), raceInformationTypeInfoObj);
    }
    return raceSolitaireInfoTypeInfoObj;
}

inline void RaceSolitaireInformation::setFirstOption(int value) {
    options[0] = value;
}

inline void RaceSolitaireInformation::setSecondOption(int value) {
    options[1] = value;
}

inline void RaceSolitaireInformation::setThirdOption(int value) {
    options[2] = value;
}

inline void *RaceSolitaireDeferred::modeTypeInfo() {
    if (!raceSolitaireTypeInfoObj[0]) {
        raceBasicTypeInfo();
        __rtti_si(raceSolitaireTypeInfoObj, raceSolitaireTypeName(), raceBasicTypeInfoObj);
    }
    return raceSolitaireTypeInfoObj;
}

inline void SolitaireState::setTime(float value) {
    time = value;
}

inline void SolitaireState::setStatus(int value) {
    status = value;
}

// Regional overlay status accessors read the edition-specific state slot.
#if GT3_REPLAY_FULL_CAR_SETTINGS
inline unsigned long examinationOverlayCounterEu(unsigned int param_0) {
    return ((RaceOverlayCounter *)param_0)->count;
}
#elif GT3_REPLAY_GHOST_TRANSMISSION
inline unsigned long solitaireOverlayStateUs(unsigned int param_0) {
    return ((RaceOverlayState *)param_0)->state;
}
#else
inline unsigned long solitaireRaceFlagJp(unsigned int param_0) {
    return ((SolitaireRaceFlag *)param_0)->flag;
}
#endif

inline unsigned long solitaireDisplayBase(unsigned int param_0) {
    return (int)(param_0 + 0xc8c0);
}
#endif

#endif
