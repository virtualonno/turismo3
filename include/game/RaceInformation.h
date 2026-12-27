#ifndef INCLUDE_GAME_RACEINFORMATION_H
#define INCLUDE_GAME_RACEINFORMATION_H

#ifdef __cplusplus
#include "core/race/race_database.h"
#ifdef GT3_EMIT_RACE_LINK_BATTLE_RTTI
#include "gt3/edition.h"
#endif

class RaceOrganization;

class RaceInformation {
    RaceDataBase database;
    int settings[6];
    unsigned long eventId;
    int entryLimit;
    int overrides[2];

public:
    RaceInformation() __asm__("initializeRaceInfo");
#ifdef GT3_EMIT_RACE_LINK_BATTLE_RTTI
    virtual void destroySlot(int flags);
    virtual unsigned long getEventId() const;
    virtual unsigned long resolvedEventId() __asm__("raceInformationResolvedId__FPv");
    virtual void setOverrideId(unsigned long) __asm__("setRaceInformationOverrideId__FPvUl");
    virtual void *query4() const __asm__("raceInformationQuery4__FPC15RaceInformation");
#if GT3_REVISED_HUD_EVENTS
    virtual int lastQuery() __asm__("raceInformationLastQuery__FUi");
#else
    virtual int lastQuery() __asm__("raceInformationLastQueryJp__FUi");
#endif
    virtual int secondOverride() const;
    virtual void setWord48(unsigned int) __asm__("raceInfoSetWord48__FUiUi");
    virtual int getEntryLimit() const;
    virtual int query9() const __asm__("raceInformationQuery9__FPC15RaceInformation");
    virtual void prepareEntry(struct LinkGridEntry *) __asm__("raceInformationReservedSlot");
    virtual void initializeGrid(RaceOrganization *organization) const;
    virtual void choosePresets(void *, int *, int) __asm__("choosePresets__14PresetSelectorP10PresetRacePii");
    virtual void chooseRange(void *, int, int) __asm__("chooseRange__14PresetSelectorP10PresetRaceii");
    virtual void *identity() __asm__("identityRaceInformation");
    int resolveFirstOverride(int fallback) const;
    int resolveSecondOverride(int fallback) const;
    static void setGridSeed(unsigned int seed);
    static void resetGridSeed();
#else
    virtual ~RaceInformation();
    unsigned long getEventId() const;
    int getEntryLimit() const;
    int resolveFirstOverride(int fallback) const;
    int resolveSecondOverride(int fallback) const;
    int secondOverride() const;
    static void setGridSeed(unsigned int seed);
    static void resetGridSeed();
    virtual void initializeGrid(RaceOrganization *organization) const;
#endif
};

#else
struct RaceInformation {
    unsigned char database[40];
    int settings[6];
    unsigned long eventId;
    int entryLimit;
    int overrides[2];
    struct RaceInformation_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACEINFORMATION_H */
