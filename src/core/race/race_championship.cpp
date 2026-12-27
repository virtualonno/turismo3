#ifdef __GNUG__
#pragma implementation "race_allocation.h"
#endif
#include <new>
#include <stddef.h>
#include <string.h>
#include "gt3/compiler.h"
#include "gt3/edition_manifest.h"
#include "core/garage/entry_list.h"
#include "core/race/engine_condition.h"
#include "core/race/race_info_header.h"
#include "core/race/race_info_players.h"
#include "core/race/race_information_slots.h"
#include "core/race/race_mode_layout.h"
#include "core/race/race_mode_registry.h"
#include "core/race/race_mode_setup.h"
#include "core/race/race_mode_slots.h"
#include "core/race/series_results.h"
#include "core/race/show_room_car.h"
#include "core/system/virtual_slot.h"
#include "core/system/rtti_runtime.h"
#include "championship_progress.h"
#include "race_allocation.h"
#include "race_modes.h"
#include "race_result.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/hud/race_display_types.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/race_pause.h"
#include "core/race/replay_pause.h"
#include "core/race/result_bars.h"

struct CarEquipmentState;
struct RaceDatabaseView;

extern void destroyGTModeInfo(RaceInfoHeader *object, int flags);
extern unsigned carBestLapTime(unsigned);
extern int racePoints(const RaceDatabaseView *, int index);
extern CarEquipmentState *copyEquipment(CarEquipmentState *dest, const CarEquipmentState *src);
extern void setEntryListSeries(unsigned int championship, const char *series);
extern void setEntryListRound(unsigned int championship, const char *round);
extern void setEntryListCurrent(unsigned int championship, unsigned int current);
extern void setRosterWord136(unsigned int championship, unsigned int limit);
extern void setEntryEquipment(EntryList *list, const CarEquipmentState *equipment, int index);
extern void copyRaceCourseEntryEquipment(unsigned int param_0, ee_u64 param_1);
extern void race_single_player_init(void *object, int playback);
extern void updateRecordOverlay(void *overlay, void *org);
extern void setResultArcadeIcons(unsigned int result, unsigned int icons);

struct ChampionshipSession {
    unsigned char profile[200];
    int mode;
};

struct ChampionshipStatus {
    unsigned char data[0x2ef28];
    EntryList championship;
    unsigned char other[0x307c8 - 0x2ef28 - sizeof(EntryList)];
    ChampionshipSession session;
};

namespace gt2k_game {
ChampionshipStatus *getGameStatus();
}

extern "C" {
void *constructGTModeInfoRaw(void *) __asm__("__10GTModeInfo");
void destroyReplayPauseRaw(void *, int) __asm__("_$_11ReplayPause");
void destroyRacePauseRaw(void *, int) __asm__("_$_9RacePause");
void destroyResultWindowRaw(void *, int) __asm__("_$_12ResultWindow");
unsigned long carDatabaseKey(const char *name);
void selectRaceInfo(void *, unsigned long);
void getSessionProfileName(const void *profile, char *out) __asm__("getName__14SessionProfilePc");
const char *entryListProfileRaw(EntryList *) __asm__("entryListProfile__FUi");
const char *entryListSeriesRaw(EntryList *) __asm__("entryListSeries__FUi");
const char *entryListRoundRaw(EntryList *) __asm__("entryListRound__FUi");
int entryListCurrentRaw(EntryList *) __asm__("entryListCurrent__FUi");
int entryListLimitRaw(EntryList *) __asm__("entryListLimit__FUi");
int entryListEntryPointsRaw(EntryList *, int) __asm__("entryListEntryPoints__FUiUi");
const CarEquipmentState *entryListEntryRaw(EntryList *, int) __asm__("entry__9EntryListi");
void setSessionProfileRaw(ChampionshipSession *, const char *, int) __asm__("set__14SessionProfilePCci");
void setStatusSlotsNameRaw(ChampionshipSession *, const char *) __asm__("setName__11StatusSlotsPCc");
int copyCarEquipmentState(...) __asm__("copyEquipment__FP17CarEquipmentStatePC17CarEquipmentState");
int selectGtModeRaceCar(...) __asm__("selectCar__21RaceGTmodeInformationUl");
void *raceSinglePlayerTypeInfo() __asm__("__tf16RaceSinglePlayer");
void *raceGTmodeInfoTypeInfo() __asm__("__tf21RaceGTmodeInformation");
extern int raceSinglePlayerTypeInfoObj[3] __asm__("__ti16RaceSinglePlayer");
extern int raceGTmodeInfoTypeInfoObj[3] __asm__("__ti21RaceGTmodeInformation");
}

struct GTModeInfoLayout {
    InfoLifetime info;
    const unsigned int *dispatch;
    int state[2];
    PlayerEquipment equipment;
};

struct GTInfoLifetime {
    RaceInfoHeader header;
    unsigned char data[sizeof(GTModeInfoLayout) - sizeof(RaceInfoHeader)];
    GTInfoLifetime() {
        constructGTModeInfoRaw(this);
    }
    ~GTInfoLifetime() { destroyGTModeInfo(&header, 0); }
};

struct ChampionshipPlayer {
    PlayerEquipment equipment;
    int state;
    int index;
    int reserved[2];
};

struct ChampionshipGridSource {
    unsigned char data[84];
    virtual ~ChampionshipGridSource();
    virtual void v2();  virtual void v3();  virtual void v4();  virtual void v5();
    virtual void v6();  virtual void v7();  virtual void v8();  virtual void v9();
    virtual void v10(); virtual void v11(); virtual void v12(); virtual void v13();
    virtual void build(RaceOrganization *organization, int first, int count);
};

struct RaceEntrySlotRecord {
    int value;
    unsigned char rest[500];
};

struct RaceEntrySlotTable {
    unsigned char base[1152];
    RaceEntrySlotRecord entries[1];
};

// What the save keeps of a ChampionshipProgress.
struct ReplayRosterRecord {
    struct Competitor {
        unsigned char equipment[488];
        int points;
        unsigned char reserved[12];
    };

    unsigned char reserved[584];
    char series[32], round[32];
    int current, limit;
    unsigned char header[8];
    Competitor competitors[8];

    void restore() const;
};

struct ChampionshipEntry {
    int points;
    unsigned char rest[0x1f8 - 4];
};

struct ChampionshipState {
    unsigned char pad000[0x480];
    int targetPoints;
    unsigned char pad484[0x678 - 0x484];
    ChampionshipEntry entries[7];
};

extern const VirtualSlot ChampionshipModeDispatch[];
extern const VirtualSlot ChampionshipInfoDispatch[];

struct ChampionshipInfo : GTInfoLifetime {
    struct ChampionshipHeader {
        char series[32];
        char round[32];
        ChampionshipHeader(RaceInfoHeader &info) { info.dispatch = reinterpret_cast<const unsigned int *>(ChampionshipInfoDispatch); }
    } names;
    int current, limit, hasGrid, reserved;
    ChampionshipPlayer players[8];
    ChampionshipInfo();
};

static inline unsigned bestLap(const RaceCarPhysics *car) {
    return carBestLapTime(reinterpret_cast<unsigned>(car));
}

static inline void attachChampionshipOverlay(unsigned char *display, void *overlay) {
    *reinterpret_cast<void **>(display + 28) = overlay;
}

static const int singleOverlayOffset = GT3_SINGLE_OVERLAY_OFFSET;

__asm__(".comm __ti16RaceChampionship,12,8");

extern int raceChampionshipTypeInfoObj[3] __asm__("__ti16RaceChampionship");
__asm__(".comm __ti27RaceChampionshipInformation,12,8");

extern int raceChampionshipInfoTypeInfoObj[3] __asm__("__ti27RaceChampionshipInformation");

ChampionshipInfo::ChampionshipInfo() : names(header) {
    for (int i = 0; i < 8; ++i) {
        char *base = reinterpret_cast<char *>(this) + i * sizeof(ChampionshipPlayer);
        *reinterpret_cast<int *>(base + offsetof(ChampionshipInfo, players[0].state)) = 0;
        *reinterpret_cast<int *>(base + offsetof(ChampionshipInfo, players[0].index)) = -1;
    }
    current = 0;
    limit = 0;
    hasGrid = 0;
}

void destroyChampionshipInfo(RaceInfoHeader *info, int flags) {
    info->dispatch = reinterpret_cast<const unsigned int *>(ChampionshipInfoDispatch);
    ChampionshipPlayer *first = reinterpret_cast<ChampionshipInfo *>(info)->players;
    if (first) {
        ChampionshipPlayer *end = first + 8;
        while (first != end)
            (--end)->~ChampionshipPlayer();
    }
    destroyGTModeInfo(info, flags);
}

void ChampionshipProgress::prepareGrid(RaceOrganization *organization) {
    if (current == 0)
        prepareOpeningGrid(organization);
    else
        prepareNextGrid(organization);
}

void ChampionshipProgress::applyPositions(RaceOrganization *organization) const {
    RaceEntryCar **entries = organization->entry->entries;
    for (int i = 0; i < 6; ++i)
        entries[i]->gridPosition = competitors[i].gridPosition;
}

// Orders the grid by best lap; entries sharing a time keep their entry order.
void ChampionshipProgress::restoreGridByLap(RaceOrganization *organization) {
    int count = 6;
    int *rank = new int[count];
    int *taken = new int[count];
    unsigned *lap = new unsigned[count];
    int i;
    for (i = 0; i < count; ++i) {
        taken[i] = 0;
        rank[i] = 0;
        lap[i] = 0;
    }
    for (i = 0; i < count; ++i)
        lap[i] = bestLap(organization->entry->entries[i]->car);
    for (i = 0; i < count; ++i) {
        for (int j = i + 1; j < count; ++j) {
            if (lap[i] != lap[j]) {
                if (lap[i] > lap[j])
                    ++rank[i];
                else
                    ++rank[j];
            }
        }
    }
    for (i = 0; i < count; ++i) {
        int slot = rank[i];
        while (taken[slot] == 1)
            ++slot;
        Competitor *entrant = &competitors[i];
        taken[slot] = 1;
        entrant->gridPosition = slot;
    }
    __builtin_delete(rank);
    __builtin_delete(taken);
    __builtin_delete(lap);
    applyPositions(organization);
}

// Orders the opponents by whole weight units carried per unit of power, lowest
// first. The player starts at the back.
void ChampionshipProgress::restoreGrid(RaceOrganization *organization) {
    int count = 6;
    competitors[0].gridPosition = count - 1;
    int *rank = new int[count];
    int *taken = new int[count];
    float *ratio = new float[count];
    int i;
    for (i = 0; i < count; ++i) {
        taken[i] = 0;
        rank[i] = 0;
        ratio[i] = 0.0f;
    }
    for (i = 0; i < count; ++i) {
        ShowRoomCar car;
        EngineCondition condition;
        car.setup(reinterpret_cast<CarEquipments *>(&organization->entry->entries[i]->spec), &condition);
        int rpm;
        int weight = reinterpret_cast<short *>(&car)[21];
        ratio[i] = weight / car.peakPower(&rpm, 0x7073, 0);
    }
    for (i = 1; i < count; ++i) {
        for (int j = i + 1; j < count; ++j) {
            if (ratio[i] != ratio[j]) {
                if (ratio[i] > ratio[j])
                    ++rank[i];
                else
                    ++rank[j];
            }
        }
    }
    for (i = 1; i < count; ++i) {
        int slot = rank[i];
        while (taken[slot] == 1)
            ++slot;
        Competitor *entrant = &competitors[i];
        taken[slot] = 1;
        entrant->gridPosition = slot;
    }
    __builtin_delete(rank);
    __builtin_delete(taken);
    __builtin_delete(ratio);
    applyPositions(organization);
}

namespace gt2k_race {

// Finds the competitor in a grid position and marks whether it is the player,
// who always holds the first entry.
SeriesResultCar ChampionshipProgress::competitor(int position) {
    for (int i = 0; i < 6; ++i) {
        if (competitors[i].gridPosition == position) {
            if (i == 0)
                competitors[0].player = FlagSet;
            else
                competitors[i].player = FlagClear;
            return competitors[i];
        }
    }
    // The original copies from a null entry when no competitor matches.
    return *static_cast<SeriesResultCar *>(0);
}

} // namespace gt2k_race

void ChampionshipProgress::captureGrid(RaceOrganization *organization) {
    int count = organization->entry->count;
    ((ChampionshipGridSource *)this)->build(organization, 1, count);
    for (int i = 1; i < count; ++i)
        copyEquipment((CarEquipmentState *)competitors[i].equipment,
                      (CarEquipmentState *)&organization->entry->entries[i]->spec);
    hasGrid = 1;
}

void ChampionshipProgress::prepareOpeningGrid(RaceOrganization *organization) {
    int i;
    int count = organization->entry->count;
    if (hasGrid) {
        for (i = 1; i < count; ++i)
            copyEquipment((CarEquipmentState *)&organization->entry->entries[i]->spec,
                          (CarEquipmentState *)competitors[i].equipment);
        organization->resetGrid();
        restoreGrid(organization);
        // A final traversal remains in the original even though its body is empty.
        for (i = 0; i < count; ++i) {}
    } else {
        captureGrid(organization);
        organization->resetGrid();
        organization->moveGridSlot(0, count - 1);
    }
}

void ChampionshipProgress::prepareNextGrid(RaceOrganization *organization) {
    int i;
    int count = organization->entry->count;
    for (i = 1; i < count; ++i)
        copyEquipment((CarEquipmentState *)&organization->entry->entries[i]->spec,
                      (CarEquipmentState *)competitors[i].equipment);
    organization->resetGrid();
    for (i = 0; i < count; ++i)
        organization->entry->entries[i]->gridPosition = competitor(i)->gridPosition;
    // A final traversal remains in the original even though its body is empty.
    for (i = 0; i < count; ++i) {}
}

void ChampionshipProgress::awardPoints(RaceOrganization *organization) {
    int count = organization->entry->count;
    RaceEntryCar *car = organization->entry->leader;
    for (int i = 0; i < count; ++i) {
        int index = car->index;
        int points = racePoints(reinterpret_cast<const RaceDatabaseView *>(this), i);
        pointsAt(index) += points;
        car = car->nextRank;
    }
}

void ChampionshipProgress::advanceRound() {
    ++current;
    int length = strlen(round);
    round[length - 1] = '0' + (current + 1) % 10;
    round[length - 2] = '0' + (current + 1) / 10;
    selectRaceInfo(this, carDatabaseKey(round));
}

int ChampionshipProgress::playerPosition(const RaceOrganization *organization) const {
    RaceEntryBase *entry = organization->entry;
    int count = entry->count;
    RaceEntryCar *car = entry->leader;
    int i;
    for (i = 0; i < count; ++i, car = car->nextRank) {
        if (car->index == 0)
            break;
    }
    return i;
}

void ChampionshipProgress::selectRound(const char *name, int continuing) {
    selectRaceInfo(this, carDatabaseKey(name));
    if (!continuing) {
        strcpy(series, name);
        strcpy(round, name);
        current = 0;
        int length = strlen(round);
        --series[length - 1];
        limit = round[length - 3] - '1';
        limit += (round[length - 4] - '0') * 10;
        for (int i = 7; i >= 0; --i) competitors[i].points = 0;
    }
}

extern "C" void raceEntrySlotNoop(void) {
}

ee_u64 championshipPointsOf(unsigned int param_0, unsigned int param_1) {
    return ((RaceEntrySlotTable *)param_0)->entries[param_1].value;
}

void ChampionshipProgress::awardOpponentPoints(RaceOrganization *organization) {
    int count = organization->entry->count;
    RaceEntryCar *car = organization->entry->leader;
    for (int i = 0; i < count; ++i) {
        int index = car->index;
        if (index != 0) {
            int points = racePoints(reinterpret_cast<const RaceDatabaseView *>(this), i);
            pointsAt(index) += points;
        }
        car = car->nextRank;
    }
}

// Puts the championship aside in the save, under the current profile's name. resumeChampionship
// takes it up again.
void ReplayRosterRecord::restore() const {
    char name[64];
    EntryList *saved = &gt2k_game::getGameStatus()->championship;
    saved->active = 1;
    getSessionProfileName(&gt2k_game::getGameStatus()->session, name);
    saved->setName(name);
    setEntryListSeries((unsigned int)saved, series);
    setEntryListRound((unsigned int)saved, round);
    setEntryListCurrent((unsigned int)saved, current);
    setRosterWord136((unsigned int)saved, limit);
    for (int i = 0; i < 8; ++i) {
        setEntryEquipment(saved, reinterpret_cast<const CarEquipmentState *>(competitors[i].equipment), i);
        saved->setValue(competitors[i].points, i);
    }
}

void resetChampionshipProgress() {
    int *progress = &gt2k_game::getGameStatus()->championship.active;
    *progress = 0;
}

void resumeChampionship(ChampionshipProgress *progress) {
    EntryList *saved = &gt2k_game::getGameStatus()->championship;
    ChampionshipSession *session = &gt2k_game::getGameStatus()->session;
    if (saved->active) {
        setSessionProfileRaw(session, entryListProfileRaw(saved), -1);
        char name[64];
        strcpy(name, entryListSeriesRaw(saved));
        ++name[strlen(name) - 1];
        setStatusSlotsNameRaw(session, name);
        session->mode = 2;
        strcpy(progress->series, entryListSeriesRaw(saved));
        strcpy(progress->round, entryListRoundRaw(saved));
        progress->current = entryListCurrentRaw(saved);
        progress->limit = entryListLimitRaw(saved);
        for (int i = 0; i < 8; ++i) {
            copyEquipment(reinterpret_cast<CarEquipmentState *>(progress->competitors[i].equipment), entryListEntryRaw(saved, i));
            progress->competitors[i].points = entryListEntryPointsRaw(saved, i);
        }
        saved->active = 0;
    }
}

int checkChampionshipStanding(void *champ) {
    ChampionshipState *p = static_cast<ChampionshipState *>(champ);
    int target = p->targetPoints;
    ChampionshipEntry *cur = p->entries;
    for (int i = 1; i < 8; ++i) {
        if (cur->points >= target) {
            return 0;
        }
        ++cur;
    }
    return 1;
}

void setChampionshipEntryCar(unsigned int param_0, ee_u64 param_1) {
    copyRaceCourseEntryEquipment((unsigned int)param_0, (ee_u64)param_1);
    copyCarEquipmentState((ee_u64)(int)(param_0 + 664), (ee_u64)param_1);
}

void selectChampionshipEntryCar(unsigned int param_0, ee_u64 param_1) {
    unsigned int val_1;

    selectGtModeRaceCar((unsigned int)param_0, (ee_u64)param_1);
    val_1 = param_0;
    copyCarEquipmentState((ee_u64)(int)(val_1 + 664), (ee_u64)(int)(val_1 + 96));
}

DEFINE_RACE_ALLOCATION(RaceChampionship)

const char *RaceChampionship::className() {
    return "RaceChampionship";
}

RaceChampionship *RaceChampionship::create() {
    return new RaceChampionship();
}

RaceChampionship *RaceChampionship::construct(void *memory) {
    return ::new (memory) RaceChampionship();
}

RaceChampionship::RaceChampionship()
    : grid(dispatch = reinterpret_cast<const unsigned int *>(ChampionshipModeDispatch)) {
    conductor = &dynamics;
}

void destroyChampionshipMode(void *race, int flags) {
    unsigned char *p = (unsigned char *)race;
    reinterpret_cast<ModeDispatchHeader *>(p)->dispatch = ChampionshipModeDispatch;
    destroyReplayPauseRaw(p + (sizeof(RaceSinglePlayer) + 0xee30), 2);
    destroyRacePauseRaw(p + (sizeof(RaceSinglePlayer) + 0xeb84), 2);
    unsigned char *resource = p + (sizeof(RaceSinglePlayer) + 0xe1dc);
    destroyResultWindowRaw(resource + 12, 2);
    reinterpret_cast<ResultBaseDispatchHeader *>(resource)->dispatch = RaceResultBaseDispatch;
    race_single_player_dtor(p, 0);
    if (flags & 1)
        RaceChampionship::operator delete(p, sizeof(RaceChampionship));
}

void setupChampionship(void *race, int mode) {
    unsigned char *p = (unsigned char *)race;
    race_single_player_init(race, mode);
    if (mode != 1) {
        race_basic_set_pause_obj(p, p + (singleOverlayOffset + 0xeb84));
        race_basic_set_result_obj(p, p + (singleOverlayOffset + 0xe1dc));
    } else {
        useReplayPause(p, p + (singleOverlayOffset + 0xee30), reinterpret_cast<SolitaireSession *>(p)->organization);
    }
}

void updateChampionshipOverlay(void *race) {
    unsigned char *r = reinterpret_cast<unsigned char *>(race);
    void *overlay = r + singleOverlayOffset;
    updateRecordOverlay(overlay, *reinterpret_cast<void **>(r + 4));
    setResultArcadeIcons(reinterpret_cast<unsigned int>(r + (singleOverlayOffset + 0xe1dc)), reinterpret_cast<unsigned int>(overlay));
    attachChampionshipOverlay(r + 0xc8c0, overlay);
}

REGISTER_RACE_MODE(RaceChampionship)

extern const VirtualSlot ChampionshipModeDispatch[] = {
    VIRTUAL_SLOT(__tf16RaceChampionship),
    VIRTUAL_SLOT(destroyChampionshipMode__FPvi),
    VIRTUAL_SLOT(update__8RaceBase),
    VIRTUAL_SLOT(drawRacePs2BaseFrame__FPvi),
    VIRTUAL_SLOT(prepareRacePs2BaseCourseFrame__FPv),
    VIRTUAL_SLOT(menuMemory__8RaceBase),
    VIRTUAL_SLOT(raceBaseDefaultQuery),
    VIRTUAL_SLOT(cameras__8RaceBase),
    VIRTUAL_SLOT(fillReplayHeader__12RecordedRaceP12ReplayHeader),
    VIRTUAL_SLOT(setupChampionship__FPvi),
    VIRTUAL_SLOT(prepareGhosts__8RaceBase),
    VIRTUAL_SLOT(replaySize__8RaceBase),
    VIRTUAL_SLOT(saveRaceBaseReplay__FPvT0),
    VIRTUAL_SLOT(fillRaceReplaySummary),
    VIRTUAL_SLOT(saveSingleReplay),
    VIRTUAL_SLOT(loadSinglePlayerReplay__FPvPUc),
    VIRTUAL_SLOT(resetSinglePlayerReplay__FPv),
    VIRTUAL_SLOT(ghostSize__8RaceBase),
    VIRTUAL_SLOT(saveRaceBaseGhostReplay__FPvT0),
    VIRTUAL_SLOT(fillTrialReplaySummary),
    VIRTUAL_SLOT(loadGhostCar__8RaceBasePv),
    VIRTUAL_SLOT(loadGhostInput__8RaceBasePv),
    VIRTUAL_SLOT(saveGhostInput__8RaceBasePv),
    VIRTUAL_SLOT(raceBaseQuery22__FPC8RaceBase),
    VIRTUAL_SLOT(keepRecord__8RaceBase),
    VIRTUAL_SLOT(className__16RaceChampionship),
    VIRTUAL_SLOT(settings__17SinglePlayerState),
    VIRTUAL_SLOT(singlePlayerModeSlotOrInput__FUiUl),
    VIRTUAL_SLOT(pollRaceScene__FPc),
    VIRTUAL_SLOT(race_single_player_update__FPvf),
    VIRTUAL_SLOT(updateRacePs2BaseFrame__FPv),
    VIRTUAL_SLOT(race_basic_handle_pause__FPv),
    VIRTUAL_SLOT(racePs2BaseUpdateNoop),
    VIRTUAL_SLOT(postRaceFinishEvents__FPv),
    VIRTUAL_SLOT(requestRacePs2BaseStop__FPv),
    VIRTUAL_SLOT(stop__8RaceBasei),
    VIRTUAL_SLOT(race_basic_finalize__FPv),
    VIRTUAL_SLOT(startRacePs2BaseSound__FPv),
    VIRTUAL_SLOT(pauseRacePs2BaseSound__FPv),
    VIRTUAL_SLOT(waitRaceFrame__FPv),
    VIRTUAL_SLOT(fitTires__8RaceBase),
    VIRTUAL_SLOT(racePlayerEntryLeafFlag__FUi),
    VIRTUAL_SLOT(runRace),
    VIRTUAL_SLOT(restartRacePs2BaseIfRequested__FPv),
    VIRTUAL_SLOT(updateChampionshipOverlay__FPv),
    VIRTUAL_SLOT(drawScene__12RaceViewportP7Surface),
    VIRTUAL_SLOT(race_basic_render_overlay__FPvi),
    VIRTUAL_SLOT(processBasicRaceCourse__FP9RaceBasicPv),
    VIRTUAL_SLOT(drawViewport__12RaceViewportP7Surfaceif),
    VIRTUAL_SLOT(drawRaceScene__FP13RaceSceneView),
    VIRTUAL_SLOT(drawShadows__15RaceScenePassesP7Surfacei),
    VIRTUAL_SLOT(drawCars__15RaceScenePassesP7Surfaceiif),
    VIRTUAL_SLOT(drawReflections__15RaceScenePassesP7Surface),
    VIRTUAL_SLOT(drawCarMeters__15RaceScenePasses),
    VIRTUAL_SLOT(drawMirror__10RaceMirrorP7Surfacei),
    CAR_FRAME_AND_FLARES_SLOTS,
};

extern const VirtualSlot ChampionshipInfoDispatch[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tf27RaceChampionshipInformation),
    VIRTUAL_SLOT(destroyChampionshipInfo__FP14RaceInfoHeaderi),
    VIRTUAL_SLOT(getEventId__C15RaceInformation),
    VIRTUAL_SLOT(raceInformationResolvedId__FPv),
    VIRTUAL_SLOT(setRaceInformationOverrideId__FPvUl),
    VIRTUAL_SLOT(createGTModeEntries__Fv),
    VIRTUAL_SLOT(informationLastQuery),
    VIRTUAL_SLOT(secondOverride__C15RaceInformation),
    VIRTUAL_SLOT(raceInfoSetWord48__FUiUi),
    VIRTUAL_SLOT(getEntryLimit__C15RaceInformation),
    VIRTUAL_SLOT(championshipPointsOf__FUiUi),
    VIRTUAL_SLOT(applyGTModeEquipment__FPvT0),
    VIRTUAL_SLOT(prepareGrid__20ChampionshipProgressP16RaceOrganization),
    VIRTUAL_SLOT(choosePresets__14PresetSelectorP10PresetRacePii),
    VIRTUAL_SLOT(chooseRange__14PresetSelectorP10PresetRaceii),
    VIRTUAL_SLOT(identityRaceInformation),
};

#define RACE_CHAMPIONSHIP_OWNER
#include "race_allocation.h"
