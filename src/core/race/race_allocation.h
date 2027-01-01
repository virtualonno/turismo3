#ifdef __GNUG__
#pragma interface
#endif

#ifndef GT3_RACE_ALLOCATION_H
#define GT3_RACE_ALLOCATION_H

#include "core/system/pdistd_allocator.h"

extern pdistd::Allocator raceHeapStorage;

// The race classes have separate sized delete symbols, but share a pool.
#define DEFINE_RACE_ALLOCATION(Type)                                      \
    void *Type::operator new(unsigned int size) {                          \
        return raceHeapStorage.allocate(size, 16);                         \
    }                                                                      \
    void Type::operator delete(void *ptr, unsigned int) {                   \
        raceHeapStorage.free(ptr);                                         \
    }

#endif

#if defined(RACE_SINGLE_PLAYER_TYPES) && !defined(GT3_RACE_SINGLE_PLAYER_TYPES)
#define GT3_RACE_SINGLE_PLAYER_TYPES
#include "gt3/edition_manifest.h"
#include "game/RaceSinglePlayerInformation.h"

struct SinglePlayerState {
    unsigned char reserved[GT3_DISPLAYED_MODE_SIZE];
    unsigned char data[196];
    void *settings();
    const void *settings() const;
};
#endif

#if defined(RACE_SINGLE_PLAYER_DEFERRED) && !defined(GT3_RACE_SINGLE_PLAYER_DEFERRED)
#define GT3_RACE_SINGLE_PLAYER_DEFERRED
extern "C" {
void __rtti_si(void *, const char *, void *);
void *raceBasicWithDisplayTypeInfo() __asm__("__tf24RaceBasicWithRaceDisplay");
void *raceInformationTypeInfo() __asm__("__tf15RaceInformation");
extern int raceBasicWithDisplayTypeInfoObj[3] __asm__("__ti24RaceBasicWithRaceDisplay");
extern int raceInformationTypeInfoObj[2] __asm__("__ti15RaceInformation");
extern int raceSinglePlayerTypeInfoObj[3] __asm__("__ti16RaceSinglePlayer");
extern int raceSinglePlayerInfoTypeInfoObj[3] __asm__("__ti27RaceSinglePlayerInformation");
}

static inline const char *raceSinglePlayerTypeName() { return "16RaceSinglePlayer"; }
static inline const char *raceSinglePlayerInfoTypeName() { return "27RaceSinglePlayerInformation"; }

struct RaceSinglePlayerDeferred {
    static void *infoTypeInfo() __asm__("__tf27RaceSinglePlayerInformation");
    static void *modeTypeInfo() __asm__("__tf16RaceSinglePlayer");
};

inline void *RaceSinglePlayerDeferred::infoTypeInfo() {
    if (!raceSinglePlayerInfoTypeInfoObj[0]) {
        raceInformationTypeInfo();
        __rtti_si(raceSinglePlayerInfoTypeInfoObj, raceSinglePlayerInfoTypeName(), raceInformationTypeInfoObj);
    }
    return raceSinglePlayerInfoTypeInfoObj;
}

inline void RaceSinglePlayerInformation::setFirstOption(int value) {
    options[0] = value;
}

inline void RaceSinglePlayerInformation::setSecondOption(int value) {
    options[1] = value;
}

inline void RaceSinglePlayerInformation::setThirdOption(int value) {
    options[2] = value;
}

inline void *RaceSinglePlayerDeferred::modeTypeInfo() {
    if (!raceSinglePlayerTypeInfoObj[0]) {
        raceBasicWithDisplayTypeInfo();
        __rtti_si(raceSinglePlayerTypeInfoObj, raceSinglePlayerTypeName(), raceBasicWithDisplayTypeInfoObj);
    }
    return raceSinglePlayerTypeInfoObj;
}

inline const void *SinglePlayerState::settings() const {
    return data;
}
#endif

#if defined(RACE_ARCADE_DEMO_OWNER) && !defined(GT3_RACE_ARCADE_DEMO_DEFERRED)
#define GT3_RACE_ARCADE_DEMO_DEFERRED

struct RaceArcadeDemo;

struct ArcadeDemoResultView {
    unsigned char pad_0[600];
    unsigned long resultId;
    unsigned int resultCode;
};

extern "C" {
void __rtti_si(void *, const char *, void *);
void *raceArcadeTypeInfo() __asm__("__tf10RaceArcade");
void *raceArcadeInfoTypeInfo() __asm__("__tf21RaceArcadeInformation");
extern int raceArcadeTypeInfoObj[3] __asm__("__ti10RaceArcade");
extern int raceArcadeInfoTypeInfoObj[3] __asm__("__ti21RaceArcadeInformation");
extern int raceArcadeDemoTypeInfoObj[3] __asm__("__ti14RaceArcadeDemo");
extern int raceArcadeDemoInfoTypeInfoObj[3] __asm__("__ti25RaceArcadeDemoInformation");
}

static inline const char *raceArcadeDemoTypeName() { return "14RaceArcadeDemo"; }
static inline const char *raceArcadeDemoInfoTypeName() { return "25RaceArcadeDemoInformation"; }

struct RaceArcadeDemoDeferred {
    static void *infoTypeInfo() __asm__("__tf25RaceArcadeDemoInformation");
    static void *modeTypeInfo() __asm__("__tf14RaceArcadeDemo");
};

inline void *RaceArcadeDemoDeferred::infoTypeInfo() {
    if (!raceArcadeDemoInfoTypeInfoObj[0]) {
        raceArcadeInfoTypeInfo();
        __rtti_si(raceArcadeDemoInfoTypeInfoObj, raceArcadeDemoInfoTypeName(), raceArcadeInfoTypeInfoObj);
    }
    return raceArcadeDemoInfoTypeInfoObj;
}

inline void setArcadeDemoResultId(unsigned int param_0, unsigned long param_1) {
    reinterpret_cast<ArcadeDemoResultView *>(param_0)->resultId = param_1;
}

inline void setArcadeDemoResultCode(unsigned int param_0, unsigned int param_1) {
    reinterpret_cast<ArcadeDemoResultView *>(param_0)->resultCode = param_1;
}

inline void *RaceArcadeDemoDeferred::modeTypeInfo() {
    if (!raceArcadeDemoTypeInfoObj[0]) {
        raceArcadeTypeInfo();
        __rtti_si(raceArcadeDemoTypeInfoObj, raceArcadeDemoTypeName(), raceArcadeTypeInfoObj);
    }
    return raceArcadeDemoTypeInfoObj;
}

inline int arcadeDemoQuery40(const RaceArcadeDemo *) {
    return 0;
}
#endif

#if defined(RACE_CHAMPIONSHIP_OWNER) && !defined(GT3_RACE_CHAMPIONSHIP_DEFERRED)
#define GT3_RACE_CHAMPIONSHIP_DEFERRED
extern "C" {
void __rtti_si(void *, const char *, void *);
void *raceSinglePlayerTypeInfo() __asm__("__tf16RaceSinglePlayer");
void *raceGTmodeInfoTypeInfo() __asm__("__tf21RaceGTmodeInformation");
extern int raceSinglePlayerTypeInfoObj[3] __asm__("__ti16RaceSinglePlayer");
extern int raceGTmodeInfoTypeInfoObj[3] __asm__("__ti21RaceGTmodeInformation");
extern int raceChampionshipTypeInfoObj[3] __asm__("__ti16RaceChampionship");
extern int raceChampionshipInfoTypeInfoObj[3] __asm__("__ti27RaceChampionshipInformation");
}

static inline const char *raceChampionshipTypeName() { return "16RaceChampionship"; }
static inline const char *raceChampionshipInfoTypeName() { return "27RaceChampionshipInformation"; }

struct RaceChampionshipDeferred {
    static void *infoTypeInfo() __asm__("__tf27RaceChampionshipInformation");
    static void *modeTypeInfo() __asm__("__tf16RaceChampionship");
};

inline void *RaceChampionshipDeferred::infoTypeInfo() {
    if (!raceChampionshipInfoTypeInfoObj[0]) {
        raceGTmodeInfoTypeInfo();
        __rtti_si(raceChampionshipInfoTypeInfoObj, raceChampionshipInfoTypeName(), raceGTmodeInfoTypeInfoObj);
    }
    return raceChampionshipInfoTypeInfoObj;
}

inline unsigned long courseWord656(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 656);
}

inline void setCourseWord656(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 656) = param_1;
}

inline unsigned long courseOffset584(unsigned int param_0) {
    return (int)(param_0 + 584);
}

inline unsigned long courseOffset616(unsigned int param_0) {
    return (int)(param_0 + 616);
}

inline int ChampionshipProgress::atEnd() const {
    return current >= limit;
}

inline unsigned long courseWord648(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 648);
}

inline void *RaceChampionshipDeferred::modeTypeInfo() {
    if (!raceChampionshipTypeInfoObj[0]) {
        raceSinglePlayerTypeInfo();
        __rtti_si(raceChampionshipTypeInfoObj, raceChampionshipTypeName(), raceSinglePlayerTypeInfoObj);
    }
    return raceChampionshipTypeInfoObj;
}
#endif

#if defined(RACE_BASE_OWNER) && !defined(GT3_RACE_BASE_DEFERRED)
#define GT3_RACE_BASE_DEFERRED
extern "C" {
extern int raceBaseTypeInfoObj[3] __asm__("__ti8RaceBase");
}

struct RaceBaseDeferred {
    static void *identity(void *player) __asm__("identityRaceBase");
    static void *typeInfo() __asm__("__tf8RaceBase");
};

inline void *RaceBaseDeferred::identity(void *player) {
    return player;
}

inline void *RaceBaseDeferred::typeInfo() {
    if (!raceBaseTypeInfoObj[0]) {
        gameObjectTypeInfo();
        __rtti_si(raceBaseTypeInfoObj, "8RaceBase", gameObjectTypeInfoObj);
    }
    return raceBaseTypeInfoObj;
}

inline void raceSetWord4(unsigned int race, unsigned int org) {
    reinterpret_cast<RacePs2BaseFieldView *>(race)->org = reinterpret_cast<RacePs2OrgCourseView *>(org);
}

inline unsigned long raceWord4(unsigned int race) {
    return (int)reinterpret_cast<RacePs2BaseFieldView *>(race)->org;
}

inline void setRaceWord8(unsigned int race, unsigned int dynamics) {
    reinterpret_cast<RacePs2BaseFieldView *>(race)->dynamics = dynamics;
}

inline unsigned long raceWord8(unsigned int race) {
    return (int)reinterpret_cast<RacePs2BaseFieldView *>(race)->dynamics;
}

inline unsigned long racePtr4Ptr56(unsigned int race) {
    return (int)reinterpret_cast<RacePs2BaseFieldView *>(race)->org->courseSlot;
}

inline unsigned long racePtr4Ptr56Word0(unsigned int race) {
    return (int)*reinterpret_cast<RacePs2BaseFieldView *>(race)->org->courseSlot;
}

inline unsigned long racePtr4Ptr56Word128(unsigned int race) {
    return (int)(*reinterpret_cast<RacePs2BaseFieldView *>(race)->org->courseSlot)->lights;
}

inline unsigned long raceWordC(unsigned int race) {
    return (int)reinterpret_cast<RacePs2BaseFieldView *>(race)->bgm;
}

inline void RaceModeState::setMode(int value) {
    mode = value;
}

inline unsigned long racePs2Word9784(unsigned int race) {
    return (int)reinterpret_cast<RacePs2BaseFieldView *>(race)->mode;
}

inline unsigned long racePs2Word9788(unsigned int race) {
    return (int)reinterpret_cast<RacePs2BaseFieldView *>(race)->audioMode;
}

inline void RaceModeState::setOption(int value) {
    option = value;
}

inline unsigned long racePs2Word978c(unsigned int race) {
    return (int)reinterpret_cast<RacePs2BaseFieldView *>(race)->active;
}

inline void RaceModeState::setStatus(int value) {
    status = value;
}

inline unsigned long racePs2Word9790(unsigned int race) {
    return (int)reinterpret_cast<RacePs2BaseFieldView *>(race)->paused;
}

inline unsigned long racePs2Word9794(unsigned int race) {
    return (int)reinterpret_cast<RacePs2BaseFieldView *>(race)->finished;
}
#endif

#if defined(REPLAY_LIFETIME_OWNER) && !defined(GT3_REPLAY_LIFETIME_DEFERRED)
#define GT3_REPLAY_LIFETIME_DEFERRED

struct ReplayLifetimeDeferred {
    static void attachEntry(GhostEntry *entry, unsigned index) __asm__("attachGhostEntry");
    static void saveEntry(GhostEntry *entry, void *dst, int flag) __asm__("saveGhostEntry");
    static void loadEntry(GhostEntry *entry, const void *src, int flag) __asm__("loadGhostEntry");
    static void resetEntry(GhostEntry *entry, int flag) __asm__("resetGhostEntry");
};

inline int ghostEntryIsEnabled(unsigned int entry) {
    return ((GhostEntry *)entry)->enabled;
}

inline unsigned long raceInputNodeIndex(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 320);
}

inline unsigned long raceInputSlotCount(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 304);
}

inline void setRaceInputPortHandle(unsigned int param_0, unsigned int param_1) {
    reinterpret_cast<unsigned int *>(param_0)[50] = param_1;
}

inline unsigned long raceInputPortHandle(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 200);
}

inline void setRaceInputLinkPeer(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 312) = param_1;
    return;
}

inline unsigned long raceInputLinkPeer(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 312);
}

inline void setRaceInputNodeIndex(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 320) = param_1;
    return;
}

inline void setRaceInputNodeMask(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 324) = param_1;
    return;
}

inline unsigned long raceInputControlStatePtr(unsigned int param_0) {
    return (int)(param_0 + 196);
}

inline void ReplayLifetimeDeferred::attachEntry(GhostEntry *entry, unsigned index) {
    attachGhostSlot(&entry->recordData, index);
}

inline void resetGhostInput(GhostEntry *entry) {
    resetGhostRecordSlot((unsigned)&entry->recordData);
}

inline void readGhostInput(GhostEntry *entry, void *input) {
    entry->recordData.buffer.read(input);
}

inline void skipGhostInput(GhostEntry *entry, int frames, int relative) {
    entry->recordData.buffer.skip(frames, relative);
}

inline void updateGhostInput(GhostEntry *entry, void *input) {
    entry->recordData.buffer.update(input);
}

inline void finishRaceInputGhost(unsigned int param_0) {
    ((GhostBuffer *)(param_0 + 204))->finish();
    return;
}

inline unsigned long raceInputReplayState(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 244);
}

inline unsigned long raceInputReplayFlags(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 252);
}

inline unsigned long raceInputGhostLength(unsigned int param_0) {
    unsigned long val_1;

    val_1 = ((GhostBuffer *)(param_0 + 204))->length();
    return val_1;
}

inline GhostRecordHeader *ghostInputHeader(GhostEntry *entry) {
    return entry->recordData.header();
}

inline void ReplayLifetimeDeferred::saveEntry(GhostEntry *entry, void *dst, int flag) {
    saveSolitaireReplayBuffer(&entry->recordData, dst, flag);
}

inline void ReplayLifetimeDeferred::loadEntry(GhostEntry *entry, const void *src, int flag) {
    loadSolitaireReplayBuffer(&entry->recordData, src, flag);
}

inline void ReplayLifetimeDeferred::resetEntry(GhostEntry *entry, int flag) {
    resetSolitaireReplayBuffer(&entry->recordData, flag);
}

inline void setGhostEntryBestRecord(unsigned int entry, unsigned int record) {
    ((GhostEntry *)entry)->bestRecord = (GhostRecordSlot *)record;
}

inline GhostRecordSlot *ghostEntryBestRecord(unsigned int entry) {
    return ((GhostEntry *)entry)->bestRecord;
}

inline void setGhostEntryActiveRecord(unsigned int entry, unsigned int record) {
    ((GhostEntry *)entry)->activeRecord = (GhostRecordSlot *)record;
}

inline GhostRecordSlot *ghostEntryActiveRecord(unsigned int entry) {
    return ((GhostEntry *)entry)->activeRecord;
}

inline unsigned long raceInputSlotsPtr(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 300);
}

inline unsigned long raceInputSlotAt(unsigned int param_0, unsigned int param_1) {
    return (int)(*(unsigned int *)(unsigned char *)(param_0 + 300) + param_1 * 0x1b00);
}

inline void setRaceInputSlotsPtr(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 300) = param_1;
    return;
}

inline unsigned long raceInputBufferStride(void) {
    return 0x8ca0;
}
#endif
