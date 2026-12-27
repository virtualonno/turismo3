#include "core/race/race_entry.h"
#include "core/race/race_info_header.h"
#include "core/race/race_info_players.h"
#include "core/race/race_information_slots.h"
#include "core/race/replay_car_record.h"
#include "core/race/replay_header.h"
#include "core/system/virtual_slot.h"
#include "game/RaceBase.h"
#include "game/RaceEntryPS2.h"
#include "game/RaceReplayInformation.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/system/rtti_runtime.h"

extern void *createRaceMode(const char *name, void *memory, unsigned int capacity);

extern "C" {
void selectRaceInfo(void *, unsigned long);
void *raceInformationTypeInfo() __asm__("__tf15RaceInformation");
extern int raceInformationTypeInfoObj[2] __asm__("__ti15RaceInformation");
}

struct ReplayRosterOwner {
    unsigned char data[88];
    unsigned char *roster;
};

struct ReplayCarState : ReplayCarRecord {
};

struct ReplayEntryRecord {
    ReplayEquipmentRecord equipment;
    EngineCondition condition;
    int carColor;
    int driverIndex;
    signed char automatic;
    signed char assisted;
    signed char tireGrade;
    signed char ghost;
    signed char human;
};

void loadReplayEquipment(ReplayCarState *car, const unsigned char *entry);

extern const VirtualSlot ReplayInfoDispatch[] = {
    VIRTUAL_SLOT(__tf21RaceReplayInformation),
    VIRTUAL_SLOT(destroyReplayInfo__FP14RaceInfoHeaderi),
    VIRTUAL_SLOT(getEventId__C21RaceReplayInformation),
    VIRTUAL_SLOT(getCourseId__C21RaceReplayInformation),
    VIRTUAL_SLOT(setRaceInformationOverrideId__FPvUl),
    VIRTUAL_SLOT(createReplayEntries__Fv),
    VIRTUAL_SLOT(informationLastQuery),
    VIRTUAL_SLOT(secondOverride__C15RaceInformation),
    VIRTUAL_SLOT(raceInfoSetWord48__FUiUi),
    VIRTUAL_SLOT(getEntryLimit__C21RaceReplayInformation),
    VIRTUAL_SLOT(raceInformationQuery9__FPC15RaceInformation),
    VIRTUAL_SLOT(loadReplayCar__FP17ReplayRosterOwnerP14ReplayCarState),
    VIRTUAL_SLOT(initializeGrid__C21RaceReplayInformationP16RaceOrganization),
    VIRTUAL_SLOT(choosePresets__14PresetSelectorP10PresetRacePii),
    VIRTUAL_SLOT(chooseRange__14PresetSelectorP10PresetRaceii),
    VIRTUAL_SLOT(identityRaceInformation),
};

__asm__(".comm __ti21RaceReplayInformation,12,8");

extern int raceReplayInfoTypeInfoObj[3] __asm__("__ti21RaceReplayInformation");

struct RaceReplayInfoImpl : InfoLifetime {
    const unsigned int *dispatch;
    ReplayHeader *replay;

    RaceReplayInfoImpl(ReplayHeader *header) __asm__("__21RaceReplayInformationP12ReplayHeader");
};

RaceReplayInfoImpl::RaceReplayInfoImpl(ReplayHeader *header)
    : dispatch(reinterpret_cast<const unsigned int *>(ReplayInfoDispatch)), replay(header) {
    selectRaceInfo(this, reinterpret_cast<const RaceReplayInformation *>(this)->getEventId());
    settings = replay->settings;
}

void destroyReplayInfo(RaceInfoHeader *object, int flags) {
    object->dispatch = reinterpret_cast<const unsigned int *>(ReplayInfoDispatch);
    destroyRaceInformation(object, flags);
}

unsigned long RaceReplayInformation::getEventId() const {
    return replay->eventId;
}

unsigned long RaceReplayInformation::getCourseId() const {
    return replay->courseId;
}

RaceEntryBase *createReplayEntries() {
    return new RaceEntryPS2();
}

int RaceReplayInformation::getEntryLimit() const {
    return replay->carCount;
}

void loadReplayCar(ReplayRosterOwner *info, ReplayCarState *car) {
    loadReplayEquipment(car, info->roster + (1304 + 640 * car->index));
}

// The replay's cars already carry their grid positions.
void RaceReplayInformation::initializeGrid(RaceOrganization *) const {}

RaceSolitaire *RaceReplayInformation::createRace(void *memory, int size) const {
    return static_cast<RaceSolitaire *>(createRaceMode(replay->className, memory, size));
}

void destroyReplayRace(RaceReplayInformation *, RaceBase *race, int freeMemory) {
    RaceBase::destroy(race, freeMemory);
}

void loadReplayEquipment(ReplayCarState *car, const unsigned char *data) {
    const unsigned char *raw = data;
    const ReplayEntryRecord *entry = reinterpret_cast<const ReplayEntryRecord *>(raw);
    ReplayCarSetup *setup = &car->setup;
    setup->equipment = entry->equipment;
    car->condition = entry->condition;
    setup->carColor = entry->carColor;
    car->driverIndex = entry->driverIndex;
    car->automatic = entry->automatic != 0;
    car->assisted = entry->assisted != 0;
    car->tireGrade = entry->tireGrade;
    car->ghost = entry->ghost != 0;
    car->human = entry->human != 0;
}

extern "C" void *raceReplayInfoTypeInfo() __asm__("__tf21RaceReplayInformation");
extern "C" void *raceReplayInfoTypeInfo() {
    if (!raceReplayInfoTypeInfoObj[0]) {
        raceInformationTypeInfo();
        __rtti_si(raceReplayInfoTypeInfoObj, "21RaceReplayInformation", raceInformationTypeInfoObj);
    }
    return raceReplayInfoTypeInfoObj;
}
