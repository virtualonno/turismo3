#include "gt3/compiler.h"
#include "gt3/edition.h"
#include "gt3/edition_bindings.h"
#include "core/race/preset_race.h"
#include "core/race/race_database.h"
#include "core/race/race_info_header.h"
#include "core/race/race_information_slots.h"
#include "core/system/pdistd_random.h"
#include "game/RaceInformation.h"
#include "race_organization.h"
#include <new>
#if GT3_REGION_HIDDEN_CARS
#include "core/garage/reguration_result.h"
#endif
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/system/unit_arena_64.h"
#include "core/system/rtti_runtime.h"

struct RaceDatabaseView;
int raceSettingCount(const RaceDatabaseView *db);
extern unsigned long raceCategoryId(unsigned);
extern void setRaceCategoryId(unsigned, unsigned long);

extern "C" {
void copyRaceOptions(int *out);
void selectRace__FP16RaceDatabaseViewUl(void *, unsigned long);
int loadCatalogPreset(RaceDatabaseView *database, int index, EntryCarSpec *spec);
void slot___tf15RaceInformation() __asm__("__tf15RaceInformation");
void slot_destroyRaceInformation() __asm__("destroyRaceInformation");
}

namespace gt2k_menu {
int isCarHiddenByRegion(int id);
}

struct RaceSelectLayout {
    unsigned char databaseHeader[24];
    unsigned char *conditions;
    unsigned char databaseAndSettings[64 - 28];
    unsigned long raceId;
    int entryLimit;
};

struct RaceInfoSlotConfig {
    unsigned char base[40];
    unsigned char options[36];
    unsigned int secondarySlot;
    unsigned int primarySlot;
};

struct PresetSelector {
    unsigned char settings[84];
    virtual ~PresetSelector();
    virtual unsigned long eventId();
    virtual unsigned long courseId();
    virtual int raceType();
    virtual RaceEntryBase *createEntry();
    virtual int entryType();
    virtual int startMode();
    virtual int playerCount();
    virtual int entryCount();
    virtual int opponentCount();
    virtual void setupEntry(RaceEntryCar *car);
    virtual void initializeGrid(PresetRace *race);
    virtual void choosePresets(PresetRace *race, int *indices, int count);
    virtual void chooseRange(PresetRace *race, int first, int end);
};

extern const VirtualSlot raceInformationDispatch[] __asm__("_vt$15RaceInformation");
unsigned int raceGridSeed = 0;

RaceInformation::RaceInformation() {
    copyRaceOptions(settings);
    eventId = 0;
    entryLimit = 0;
    overrides[0] = 0;
    overrides[1] = 0;
}

extern "C" void destroyRaceInformation(char *info, int flags) {
    reinterpret_cast<RaceInfoHeader *>(info)->dispatch =
        reinterpret_cast<const unsigned int *>(raceInformationDispatch);
    reinterpret_cast<RaceDataBase *>(info)->RaceDataBase::~RaceDataBase();
    if (flags & 1)
        __builtin_delete(info);
}

extern "C" void selectRaceInfo(char *infoPtr, unsigned long id) {
    RaceSelectLayout *info = reinterpret_cast<RaceSelectLayout *>(infoPtr);
    info->raceId = id;
    selectRace__FP16RaceDatabaseViewUl(info, id);
    int limit = info->conditions[437];
    if (info->entryLimit > limit)
        info->entryLimit = limit;
}

unsigned long RaceInformation::getEventId() const {
    return eventId;
}

unsigned long raceInformationResolvedId(void *info) {
    return raceCategoryId((unsigned)info);
}

void setRaceInformationOverrideId(void *info, unsigned long id) {
    setRaceCategoryId((unsigned)info, id);
}

int raceInformationQuery4(const RaceInformation *) { return 0; }

int RaceInformation::resolveFirstOverride(int fallback) const {
    int value = overrides[0];
    int result = 0;
    if (value >= 0)
        result = value ? value : fallback;
    return result;
}

#if !GT3_REVISED_HUD_EVENTS
int raceInformationLastQueryJp(unsigned int info) {
    return (int)reinterpret_cast<const RaceInfoSlotConfig *>(info)->secondarySlot;
}
#else
int raceInformationLastQuery(unsigned int info) {
    return (int)reinterpret_cast<const RaceInfoSlotConfig *>(info)->secondarySlot;
}
#endif

int RaceInformation::resolveSecondOverride(int fallback) const {
    int value = overrides[1];
    int result = 0;
    if (value >= 0)
        result = value ? value : fallback;
    return result;
}

int RaceInformation::secondOverride() const {
    return overrides[1];
}

void raceInfoSetWord48(unsigned int info, unsigned int entryLimit) {
    reinterpret_cast<RaceSelectLayout *>(info)->entryLimit = entryLimit;
}

int RaceInformation::getEntryLimit() const {
    return entryLimit;
}

extern "C" void raceInformationReservedSlot() {}

void RaceInformation::initializeGrid(RaceOrganization *organization) const {
    organization->resetGrid();
}

void RaceInformation::setGridSeed(unsigned int seed) {
    raceGridSeed = seed;
}

void PresetSelector::choosePresets(PresetRace *race, int *indices, int count) {
    RaceDatabaseView *database = reinterpret_cast<RaceDatabaseView *>(this);
    int total = raceSettingCount(database);
    if (count > 0) {
        int *used = static_cast<int *>(__builtin_alloca(total * sizeof(int)));
#if GT3_PRESET_GRID_TRACKS_HIDDEN
        int remaining = total;
#endif
        int i;
        for (i = 0; i < total; ++i) {
#if GT3_PRESET_GRID_TRACKS_HIDDEN
            used[i] = gt2k_menu::isCarHiddenByRegion(lookupPresetCarId((unsigned int)this, i));
            if (used[i]) --remaining;
#elif GT3_REGION_HIDDEN_CARS
            used[i] = gt2k_menu::isCarHiddenByRegion(lookupPresetCarId((unsigned int)this, i));
#else
            used[i] = 0;
#endif
        }
#if !GT3_PRESET_GRID_TRACKS_HIDDEN
        int remaining = total;
#endif
        for (i = 0; i < count; ++i) {
            EntryCarSpec *spec = &race->grid->cars[indices[i]]->spec;
            int index = (int)(pdistd::randFloat01(&raceGridSeed) * total);
            if (remaining) {
                while (used[index]) index = (index + 1) % total;
                used[index] = 1;
                --remaining;
            }
            loadCatalogPreset(database, index, spec);
        }
        assignGridColors(race, &raceGridSeed);
    }
}

void PresetSelector::chooseRange(PresetRace *race, int first, int end) {
    int count = end - first;
    if (count > 0) {
        int *indices = static_cast<int *>(__builtin_alloca(count * sizeof(int)));
        for (int i = 0; i < count; ++i)
            indices[i] = i + first;
        choosePresets(race, indices, count);
    }
}

int raceInformationQuery9(const RaceInformation *) { return 0; }

void RaceInformation::resetGridSeed() {
    raceGridSeed = 0x87654321U;
}

extern "C" void *identityRaceInformation(void *player) { return player; }

ee_u64 raceInfoSlotOptions(unsigned int info) {
    return (int)((RaceInfoSlotConfig *)info)->options;
}

void raceInfoSetPrimarySlot(unsigned int info, unsigned int value) {
    ((RaceInfoSlotConfig *)info)->primarySlot = value;
}

void raceInfoSetSecondarySlot(unsigned int info, unsigned int value) {
    ((RaceInfoSlotConfig *)info)->secondarySlot = value;
}

extern const VirtualSlot raceInformationDispatch[] = {
    VIRTUAL_SLOT(__tf15RaceInformation),
    VIRTUAL_SLOT(destroyRaceInformation),
    VIRTUAL_SLOT(getEventId__C15RaceInformation),
    VIRTUAL_SLOT(raceInformationResolvedId__FPv),
    VIRTUAL_SLOT(setRaceInformationOverrideId__FPvUl),
    VIRTUAL_SLOT(raceInformationQuery4__FPC15RaceInformation),
    VIRTUAL_SLOT(informationLastQuery),
    VIRTUAL_SLOT(secondOverride__C15RaceInformation),
    VIRTUAL_SLOT(raceInfoSetWord48__FUiUi),
    VIRTUAL_SLOT(getEntryLimit__C15RaceInformation),
    VIRTUAL_SLOT(raceInformationQuery9__FPC15RaceInformation),
    VIRTUAL_SLOT(raceInformationReservedSlot),
    VIRTUAL_SLOT(initializeGrid__C15RaceInformationP16RaceOrganization),
    VIRTUAL_SLOT(choosePresets__14PresetSelectorP10PresetRacePii),
    VIRTUAL_SLOT(chooseRange__14PresetSelectorP10PresetRaceii),
    VIRTUAL_SLOT(identityRaceInformation),
};

__asm__(".comm __ti15RaceInformation,8,8");

extern "C" {
extern int __ti15RaceInformation[2];

void *__tf15RaceInformation() {
    if (!__ti15RaceInformation[0])
        __rtti_user(__ti15RaceInformation, "15RaceInformation");
    return __ti15RaceInformation;
}
}
