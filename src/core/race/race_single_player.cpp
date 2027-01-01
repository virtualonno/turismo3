#ifdef __GNUG__
#pragma implementation "race_allocation.h"
#endif
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"
#include "core/camera/shot_bank.h"
#define GT3_EMIT_RACE_DISPLAY_BASE_RTTI
#include "core/hud/race_display_base.h"
#include "core/race/display_race_events.h"
#include "core/race/grid_setup.h"
#include "core/race/player_equipment_view.h"
#include "core/race/race_info_players.h"
#include "core/race/race_information_slots.h"
#include "core/race/race_input.h"
#include "core/race/race_mode_layout.h"
#include "core/race/race_mode_registry.h"
#include "core/race/race_mode_slots.h"
#include "core/system/control_registry.h"
#include "game/RaceEntryPS2.h"
#include "game/RacePS2Base.h"
#include "game/RaceSinglePlayerInformation.h"
#define RACE_SINGLE_PLAYER_TYPES
#include "race_allocation.h"
#include "race_modes.h"
#include "race_organization.h"
#include <new>
#include "core/system/rtti_runtime.h"
#include "core/hud/race_display_types.h"
#include "core/system/unit_arena.h"
extern UnitArena<64> raceModelArena;
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"

struct RaceDatabaseView;

extern void raceCategoryId(unsigned int arg);
extern int raceCategoryType(RaceDatabaseView *db, unsigned long key);
extern void setRaceCategoryId(unsigned int db, unsigned long key);
extern void race_basic_with_race_display_dtor(void *racePtr, int flags);
extern void race_basic_init(void *object, int playback);
extern void race_basic_update(void *object, float seconds);
extern void setGhostLock(GhostEntry *entry, int locked);
extern void saveSolitaireReplayBuffer(void *, void *, int);
extern void loadSolitaireReplayBuffer(void *buffer, const void *dest, int);
extern void resetSolitaireReplayBuffer(void *, int);

extern "C" {
void *constructRaceBasicWithDisplayRaw(void *) __asm__("__24RaceBasicWithRaceDisplay");
void constructRaceInputHeaderRaw(void *) __asm__("__15RaceInputHeader");
void destroyRaceInputHeaderRaw(void *, int) __asm__("_$_15RaceInputHeader");
void attachGhostSlot(void *, unsigned);
int getDefaultRaceInput(...);
void *raceBasicWithDisplayTypeInfo() __asm__("__tf24RaceBasicWithRaceDisplay");
void *raceInformationTypeInfo() __asm__("__tf15RaceInformation");
extern int raceBasicWithDisplayTypeInfoObj[3] __asm__("__ti24RaceBasicWithRaceDisplay");
extern int raceInformationTypeInfoObj[2] __asm__("__ti15RaceInformation");
}

extern const VirtualSlot SinglePlayerInfoDispatch[];
extern const VirtualSlot singlePlayerModeDispatch[];

struct SinglePlayerInfo : InfoLifetime {
    const unsigned int *dispatch;
    PlayerRecord player;
    SinglePlayerInfo();
};

struct SinglePlayerCourse {
    char data[32];
    unsigned long category;
    char settings[32];
    int type;
    void select(unsigned long id);
};

struct SinglePlayerInputLifetime {
    unsigned char data[196];
    int ghost[2];
    unsigned char pad[0x180 - 204];

    void resetGhost() {
        int *slot = ghost;
        slot[1] = 0;
        attachGhostSlot(slot, 0);
    }
    SinglePlayerInputLifetime(const unsigned int *) {
        constructRaceInputHeaderRaw(this);
    }
    ~SinglePlayerInputLifetime() { destroyRaceInputHeaderRaw(this, 0); }
};

struct DisplayModeLifetime {
    const unsigned int *dispatch;
    unsigned char data[GT3_DISPLAYED_MODE_SIZE - 4];
    DisplayModeLifetime() { constructRaceBasicWithDisplayRaw(this); }
    ~DisplayModeLifetime() { race_basic_with_race_display_dtor(this, 0); }
};

struct SinglePlayerCtor : DisplayModeLifetime {
    SinglePlayerInputLifetime input;
    SinglePlayerCtor() __asm__("__16RaceSinglePlayer");
};

struct SinglePlayerRaceView {
    unsigned char ps2Storage[sizeof(RacePS2Base)];
    void *pause;
    void *result;
    RaceDisplayBase *display;
    int layout;
    unsigned char reservedLayout[0xc8c0 - 0xc890];
    unsigned char displayState[displayedModeSize - 0xc8c0];
    RaceInputHeader driving;
    RacePS2Base *ps2() { return reinterpret_cast<RacePS2Base *>(this); }
};

static inline ShotBank *raceShots(SinglePlayerRaceView *race) {
    return reinterpret_cast<ShotBank *>(race->ps2()->cameras());
}

static inline int shownCar(ShotBank *shots) {
    return shots->channels[shots->current].selection.first;
}

static inline int inputEnded(const GhostBuffer *recording) {
    return recording->state[5];
}

static inline void *singlePlayerRecord(void *race) {
    return static_cast<unsigned char *>(race) + sizeof(RaceSinglePlayer) - 0xbc;
}

SinglePlayerInfo::SinglePlayerInfo() : dispatch(reinterpret_cast<const unsigned int *>(SinglePlayerInfoDispatch)) {
    player.clear();
    category = EquippedRaceCategory;
}

void destroySinglePlayerInfo(RaceInfoHeader *object, int flags) {
    object->dispatch = reinterpret_cast<const unsigned int *>(SinglePlayerInfoDispatch);
    destroyCarEquipments(reinterpret_cast<unsigned char *>(object) + 112, 2);
    destroyRaceInformation(object, flags);
}

void setRaceSelectionSlot(unsigned int slot) {
    raceCategoryId(slot);
}

void SinglePlayerCourse::select(unsigned long id) {
    setRaceCategoryId(reinterpret_cast<unsigned int>(this), id);
    int categoryType = raceCategoryType(reinterpret_cast<RaceDatabaseView *>(this), category);
    switch (categoryType) {
    case 2: type = 2; break;
    case 1: type = 4; break;
    }
}

RaceEntryBase *createSinglePlayerEntries() {
    return new RaceEntryPS2();
}

void applySinglePlayerEquipment(void *info, void *car) {
    unsigned char *c = reinterpret_cast<unsigned char *>(car);
    if (*reinterpret_cast<int *>(c + 0x14) == 0) {
        unsigned char *src = reinterpret_cast<unsigned char *>(info) + 0x58;
        CarEquipmentState *dst = reinterpret_cast<CarEquipmentState *>(c + 0x20);
        copyEquipment(dst, reinterpret_cast<const CarEquipmentState *>(src + 0x18));
        reinterpret_cast<EquipmentSlot *>(dst)->id = 256;
        if (reinterpret_cast<EquipmentSlot *>(dst)->enabled != 0) {
            *reinterpret_cast<int *>(c + 0x20e8) = *reinterpret_cast<int *>(src + 0x10);
            *reinterpret_cast<int *>(c + 0x20e4) = *reinterpret_cast<int *>(src + 0x0c);
        }
    }
}

void prepareSinglePlayerGrid(GridSetupInfo *info, RaceOrganization *org) {
    preparePlayerGrid(info, org);
}

int RaceSinglePlayerInformation::selectCar(unsigned long id) {
    carId = id;
    EntryCarSpec *spec = &car;
    int result = spec->setCarId(id);
    spec->selected = EntrySelected;
    return result;
}

void RaceSinglePlayerInformation::selectColor(int index) {
    colorIndex = index;
    car.setColorIndex(index);
}

void PlayerInfoView::setSinglePlayerEquipment(CarEquipmentState equipment) {
    copyEquipment(&car, &equipment);
}

DEFINE_RACE_ALLOCATION(RaceSinglePlayer)

const char *RaceSinglePlayer::className() {
    return "RaceSinglePlayer";
}

RaceSinglePlayer *RaceSinglePlayer::create() {
    return new RaceSinglePlayer();
}

RaceSinglePlayer *RaceSinglePlayer::construct(void *memory) {
    return ::new (memory) RaceSinglePlayer();
}

SinglePlayerCtor::SinglePlayerCtor() : input(dispatch = reinterpret_cast<const unsigned int *>(singlePlayerModeDispatch)) {
    controlRegistry.add(reinterpret_cast<Control *>(&input), 20);
    input.resetGhost();
}

void race_single_player_dtor(void *racePtr, int flags) {
    unsigned char *r = (unsigned char *)racePtr;
    *reinterpret_cast<const VirtualSlot **>(r) = singlePlayerModeDispatch;
    unsigned char *sub = r + displayedModeSize;
    controlRegistry.remove(reinterpret_cast<Control *>(sub));
    reinterpret_cast<RaceInputHeader *>(sub)->RaceInputHeader::~RaceInputHeader();
    race_basic_with_race_display_dtor(r, 0);
    if (flags & 1)
        RaceSinglePlayer::operator delete(r, singlePlayerModeSize);
}

void *SinglePlayerState::settings() { return data; }

unsigned long singlePlayerModeSlotOrInput(unsigned int race, unsigned long slotId) {
    unsigned long result;

    if (slotId == 256) {
        result = (unsigned long)(int)(race + displayedModeSize);
    } else {
        result = getDefaultRaceInput();
    }
    return result;
}

#if GT3_RACE_RETRY_PARAMETER
void saveSinglePlayerReplay(unsigned int race, unsigned int file) {
    saveSolitaireReplayBuffer(singlePlayerRecord(reinterpret_cast<void *>(race)),
                              reinterpret_cast<unsigned char *>(file) + 0x191c, 1);
}
#else
void saveSinglePlayerReplayJp(unsigned int race, unsigned int file) {
    saveSolitaireReplayBuffer((void *)(race + 0x13e04), (void *)(file + 0x191c), 1);
}
#endif

void loadSinglePlayerReplay(void *race, unsigned char *file) {
    *reinterpret_cast<int *>(file + 0x1918) = 1;
    loadSolitaireReplayBuffer(singlePlayerRecord(race), file, 1);
}

void resetSinglePlayerReplay(void *race) {
    resetSolitaireReplayBuffer(singlePlayerRecord(race), 1);
}

void race_single_player_init(void *object, int playback) {
    SinglePlayerRaceView *race = static_cast<SinglePlayerRaceView *>(object);
    race_basic_init(race, playback);
    setGhostLock(reinterpret_cast<GhostEntry *>(&race->driving), race->ps2()->mode);
}

void race_single_player_update(void *object, float seconds) {
    SinglePlayerRaceView *race = static_cast<SinglePlayerRaceView *>(object);
    race_basic_update(race, seconds);
    static_cast<DisplayRaceEvents *>(race->ps2()->organization)->updateStart();
    if (race->display) {
        race->display->setPreviewCar(shownCar(raceShots(race)));
        race->display->setVisibleMode(raceShots(race)->channels[0].view->selectedIndex());
        race->display->advance();
    }
    static_cast<DisplayRaceEvents *>(race->ps2()->organization)->drain();
    switch (race->ps2()->mode) {
    case 0:
        if (inputEnded(&race->driving.replay.buffer)) {
            RaceEventQueue *events = &static_cast<DisplayRaceEvents *>(race->ps2()->organization)->queue;
            events->post(RaceEventQueue::ReplayFinished, 0, 2);
        }
        break;
    case 1:
        if (inputEnded(&race->driving.replay.buffer))
            static_cast<DisplayRaceEvents *>(race->ps2()->organization)->queue.post(1, 0, 0);
        break;
    case 2:
        break;
    }
}

REGISTER_RACE_MODE(RaceSinglePlayer)

__asm__(".comm __ti16RaceSinglePlayer,12,8\n"
        ".comm __ti27RaceSinglePlayerInformation,12,8");

extern const VirtualSlot singlePlayerModeDispatch[] = {
    RACE_SINGLE_PLAYER_DISPATCH_SLOTS(
        __tf16RaceSinglePlayer,
        race_single_player_dtor__FPvi,
        race_single_player_init__FPvi,
        className__16RaceSinglePlayer,
        racePs2BaseNoop
    ),
};

extern const VirtualSlot SinglePlayerInfoDispatch[] = {
    VIRTUAL_SLOT(__tf27RaceSinglePlayerInformation),
    VIRTUAL_SLOT(destroySinglePlayerInfo__FP14RaceInfoHeaderi),
    VIRTUAL_SLOT(getEventId__C15RaceInformation),
    VIRTUAL_SLOT(setRaceSelectionSlot__FUi),
    VIRTUAL_SLOT(select__18SinglePlayerCourseUl),
    VIRTUAL_SLOT(createSinglePlayerEntries__Fv),
    VIRTUAL_SLOT(informationLastQuery),
    VIRTUAL_SLOT(secondOverride__C15RaceInformation),
    VIRTUAL_SLOT(raceInfoSetWord48__FUiUi),
    VIRTUAL_SLOT(getEntryLimit__C15RaceInformation),
    VIRTUAL_SLOT(raceInformationQuery9__FPC15RaceInformation),
    VIRTUAL_SLOT(applySinglePlayerEquipment__FPvT0),
    VIRTUAL_SLOT(prepareSinglePlayerGrid__FP13GridSetupInfoP16RaceOrganization),
    VIRTUAL_SLOT(choosePresets__14PresetSelectorP10PresetRacePii),
    VIRTUAL_SLOT(chooseRange__14PresetSelectorP10PresetRaceii),
    VIRTUAL_SLOT(identityRaceInformation),
};

#define RACE_SINGLE_PLAYER_DEFERRED
#include "race_allocation.h"
