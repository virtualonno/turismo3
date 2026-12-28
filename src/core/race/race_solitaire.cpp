#ifdef __GNUG__
#pragma implementation "solitaire_layout.h"
#endif
#include <new>
#include <string.h>
#include "gt3/compiler.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"
#include "core/graphics/surface.h"
#include "core/hud/race_message_clear.h"
#include "core/hud/split_display.h"
#include "core/race/battle_mode_common.h"
#include "core/race/display_race_events.h"
#include "core/race/engine_condition.h"
#include "core/race/ghost_view.h"
#include "core/race/player_equipment_view.h"
#include "core/race/race_entry.h"
#include "core/race/race_info_players.h"
#include "core/race/race_information_slots.h"
#include "core/race/race_input.h"
#include "core/race/race_mode_dispatch.h"
#include "core/race/race_mode_helpers.h"
#include "core/race/race_mode_registry.h"
#include "core/race/race_mode_setup.h"
#include "core/race/race_mode_slots.h"
#define RACE_SOLITAIRE_OWNER
#include "core/race/solitaire_layout.h"
#include "core/race/solitaire_state.h"
#include "core/race/solitaire_update.h"
#include "core/system/control.h"
#include "core/system/control_registry.h"
#include "core/system/rtti_runtime.h"
#include "core/system/virtual_slot.h"
#include "game/RaceBase.h"
#include "game/RaceEntryPS2.h"
#include "game/RaceSolitaireEntry.h"
#include "game/RaceSolitaireInformation.h"
#include "race_allocation.h"
#include "race_modes.h"
#include "core/system/unit_arena.h"

extern template class UnitArena<64>;
extern UnitArena<64> raceModelArena;
extern unsigned char raceModeDatabase[];
extern const VirtualSlot SolitaireModeDispatch[];
extern const VirtualSlot SolitaireInfoDispatch[];

struct SolitaireEntryDispatchBlock {
    VirtualSlot slots[6];
    char rtti13RaceSolitaire[16];
    char rtti24RaceSolitaireInformation[32];
    char rtti18RaceSolitaireEntry[24];
    char rtti11RaceMiniMap[16];
    char rtti21RaceOnboardSpeedmeter[24];
    char rtti20RaceRemoteTachometer[24];
    char rtti21RaceOnboardTachometer[24];
    char rtti13RaceMeterBase[16];
    char rtti14RaceCameraBase[24];
    char rtti20RaceValueDisplayBase[24];
    char rtti15RaceDisplayBase[24];
    char rttiUnitArenaBlock[24];
};
extern "C" {
extern const SolitaireEntryDispatchBlock solitaireEntryDispatch;
}

extern void race_basic_dtor(void *, int);
extern void race_basic_init(void *, int);
extern void race_basic_finalize(void *);
extern void race_basic_update(void *, float);
extern void race_basic_render_overlay(void *, int);
extern void saveRaceBaseReplay(void *, void *);
extern void saveRaceBaseGhostReplay(void *, void *);
extern void resetReplayGhostState(void *);
extern void resetReplaySlot(GhostRecordSlot *, int);
extern void resetSolitaireReplayBuffer(void *, int);
extern void loadSolitaireReplayBuffer(void *, const void *, int);
extern void *saveSolitaireReplayBuffer(void *, void *, int);
extern void setRaceReplayViewStateArg(void *, int, int);
extern void setGhostLock(GhostEntry *, int);
extern void closeGhostView(void *);
extern void copyGhostFrames(GhostRecordSlot *, GhostRecordSlot *);
extern int findRaceLayout(void *, const char *);
extern void race_split_display_initialize(void *, int, int, int);
extern void race_split_display_advance(void *);
extern void race_split_display_set_current_car(void *, int);
extern void race_split_display_set_preview_car(void *, int);
extern void race_split_display_set_view(void *, int);
extern void race_split_display_draw_active(void *, int);
extern unsigned long resetGhostRecordSlot(unsigned int);

struct SolitaireRecordHeader {
    unsigned int reserved[4];
    unsigned int bestTime;
    unsigned char data[6912 - 20];
};

extern "C" {
void constructRaceInputHeaderRaw(void *) __asm__("__15RaceInputHeader");
void destroyRaceInputHeaderRaw(void *, int) __asm__("_$_15RaceInputHeader");
void constructRaceSplitDisplayRaw(void *) __asm__("__16RaceSplitDisplay");
void destroyRaceSplitDisplayRaw(void *, int) __asm__("_$_16RaceSplitDisplay");
void constructGhostRecordSlotRaw(void *) __asm__("__15GhostRecordSlot");
void destroyGhostRecordSlotRaw(void *, int) __asm__("_$_15GhostRecordSlot");
void attachGhostSlot(void *, unsigned);
void *getDefaultRaceInput(void *, int);
int secondaryMarkerCount__C16RaceOrganization(const SolitaireOrganization *organization);
void copyGhostRecord(GhostRecordSlot *out, GhostRecordSlot *in);
void post__14RaceEventQueueiii(void *, int, int, int);
void *raceBasicTypeInfo() __asm__("__tf9RaceBasic");
void *raceInformationTypeInfo() __asm__("__tf15RaceInformation");
void *raceEntryPs2TypeInfo() __asm__("__tf12RaceEntryPS2");
extern int raceBasicTypeInfoObj[3] __asm__("__ti9RaceBasic");
extern int raceInformationTypeInfoObj[2] __asm__("__ti15RaceInformation");
extern int raceEntryPs2TypeInfoObj[3] __asm__("__ti12RaceEntryPS2");
}

extern void resetSolitaireGhostWithStream(void *ghost, void *stream) __asm__("resetSolitaireGhost__FPv");
void *solitaireActiveSlotPtr(void *race);
void *solitaireActiveReplayPtr(void *race);
void finishSolitaireGhostView(void *race);

struct SolitaireEntryLayout {
    unsigned char base[28];
    const void *vtable;
    unsigned char entryData[64];
};

struct SolitaireEntryState {
    int current;
    int capacity;
    int *activePtr;
    int entryListLinks[5];
    int slotA;
    int primaryLinks[6];
    int slotB;
    int alternateLinks[6];
    int savedA;
    int savedB;

    void selectSlot(int alternate);
};

struct SoloRecord : PlayerRecord {
    SoloRecord() { clear(); }
};

struct SolitaireInfo : InfoLifetime {
    const unsigned int *dispatch;
    SoloRecord player;
    SolitaireInfo();
};

struct SolitaireBase {
    const unsigned int *dispatch;
    unsigned char state[0xc8c0 - 4];
    SolitaireBase() __asm__("__9RaceBasic");
    ~SolitaireBase() { race_basic_dtor(this, 0); }
};

struct SolitaireRecord {
    int state, initialized;
    unsigned char data[0x60 - 8];
    SolitaireRecord() { constructGhostRecordSlotRaw(this); }
    ~SolitaireRecord() { destroyGhostRecordSlotRaw(this, 0); }
    GhostRecordSlot *slot() { return reinterpret_cast<GhostRecordSlot *>(this); }
    SolitaireRecordHeader *header() { return reinterpret_cast<SolitaireRecordHeader *>(slot()->header()); }
    void prepare(int index) {
        initialized = 2;
        attachGhostSlot(this, 1);
        resetReplaySlot(slot(), index);
    }
};

struct SolitaireInput {
    unsigned char control[196];
    struct Recording {
        int state;
        enum Mode { Idle, RecordingLap, Playback } mode;
        unsigned char data[0x60 - 8];
        void attach(unsigned index) {
            mode = Idle;
            attachGhostSlot(this, index);
        }
    } recording;
    SolitaireRecord *bestRecord, *activeRecord;
    unsigned char reserved[20];
    int enabled, active;
    void attach(int index) { recording.attach(index); }
    void setBest(SolitaireRecord *slot) { bestRecord = slot; }
    void setActive(SolitaireRecord *slot) { activeRecord = slot; }
    void enable() { enabled = 1; }
    void reset() { recording.mode = Recording::Idle; }
    explicit SolitaireInput(const unsigned int * = 0) { constructRaceInputHeaderRaw(this); }
    ~SolitaireInput() { destroyRaceInputHeaderRaw(this, 0); }
};

struct SolitaireDisplay {
    unsigned char state[GT3_SOLITAIRE_DISPLAY_STATE_SIZE];
#if GT3_REPLAY_GHOST_TRANSMISSION
    int status;
#endif
    SolitaireDisplay() { constructRaceSplitDisplayRaw(this); }
    ~SolitaireDisplay() { destroyRaceSplitDisplayRaw(this, 0); }
};

#if GT3_REPLAY_FULL_CAR_SETTINGS
struct GhostEquipment {
    unsigned char data[464];
    EngineCondition engine;
    unsigned char reserved[16];
};
#endif

struct SolitaireConstruction : SolitaireBase {
    SolitaireInput player, replay, firstGhost, secondGhost;
    SolitaireDisplay display;
#if GT3_REPLAY_FULL_CAR_SETTINGS
    GhostEquipment firstCar, secondCar;
#endif
    SolitaireRecord best, current;
    int recording, replaySelected;
    GhostViewStorage view;
    unsigned char *memory;
    unsigned bytes;
    SolitaireConstruction() __asm__("__13RaceSolitaire");
    void allocateGhostView();
};

struct SolitaireGhostState {
    const unsigned int *dispatch;
    unsigned char basic[0xc8c0 - 4];
    RaceInputHeader inputs[4];
    unsigned char display[GT3_SOLITAIRE_RECORDS_OFFSET - 0xcde0];
    GhostRecordSlot records[2];
    unsigned char reserved[8];
    GhostViewStorage view;
    unsigned char *memory;
    unsigned bytes;
};

struct ReplayGhostOwner {
    unsigned char controlHeader[196];
    unsigned char ghost[1];
};

struct SolitaireGhostRecords {
    unsigned char header[0x12c];
    int records;
};

struct ReplaySlotStatus {
    unsigned char data[320];
    int ready;
};

struct SolitaireHud {
    virtual ~SolitaireHud();
    virtual void v2();
    virtual void update();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void setDriverIndex(int index);
    virtual void setViewMode(int mode);
};

struct SolitaireGhostSlot {
    unsigned char data[244];
    int finished;
    unsigned char replay[320 - 248];
    int ready;
};

struct SolitaireRun : RaceModeControllerView {
    DisplayRaceEvents *race;
    unsigned char basic[0x9784 - 8];
    int mode;
    unsigned char modeState[0xc888 - 0x9788];
    SolitaireHud *hud;
    unsigned char ghosts[0xcde0 - 0xc88c];
    SplitDisplay display;
    unsigned char displayTail[solitaireRecordsOffset - 0xcde0 - sizeof(SplitDisplay)];
    unsigned char records[2][0x60];
    int showGhost;
    int replaySelected;
    unsigned char reserved[0x40];
    float fixedStep;

    SolitaireGhostSlot *recording() { return static_cast<SolitaireGhostSlot *>(solitaireActiveSlotPtr(this)); }
    SolitaireGhostSlot *playback() { return static_cast<SolitaireGhostSlot *>(solitaireActiveReplayPtr(this)); }
    int playbackFinished() {
        if (playback()->ready)
            return 1;
        return playback()->finished;
    }
    void update(float delta);
};

struct SolitaireOrganizationView {
    unsigned char base[112];
    int splitActive;
};

struct SolitaireRaceOverlay {
    unsigned char base[4];
    SolitaireOrganizationView *organization;
    unsigned char state[0xcde0 - 8];
    SplitDisplay split;
};

enum { ModelBlockSize = 0xa8000, GhostViewBlocks = 3, GhostButton = 0x100 };

static inline void orderBlocks(unsigned char *&low, unsigned char *&high) {
    if (high < low) {
        unsigned char *block = low;
        low = high;
        high = block;
    }
}

static inline void markReady(ReplaySlotStatus *slot) {
    slot->ready = 1;
}

static inline unsigned newlyPressed(const Control *control) {
    unsigned down = control->current.banks[0] & control->last.mask;
    unsigned wasUp = ~control->last.banks[0] & control->current.mask;
    return down & wasUp;
}

DEFINE_RACE_ALLOCATION(RaceSolitaireEntry)

RaceSolitaireEntry::RaceSolitaireEntry() : state(0), count(0) {
    vtable = &solitaireEntryDispatch;
}

extern "C" void destroySolitaireEntry(SolitaireEntryLayout *entry, int flags) {
    entry->vtable = &solitaireEntryDispatch;
    destroyRaceEntryPs2(entry, 0);
    if (flags & 1)
        RaceSolitaireEntry::operator delete(entry, 96);
}

void SolitaireEntryState::selectSlot(int alternate) {
    if (alternate) {
        savedA = current;
        if (!savedB) {
            savedB = current != 0;
        }
        activePtr = &slotB;
        current = savedB;
        slotB = slotA;
    } else {
        savedB = current;
        current = savedA;
        activePtr = &slotA;
    }
}

SolitaireInfo::SolitaireInfo() : dispatch(reinterpret_cast<const unsigned int *>(SolitaireInfoDispatch)) {}

void destroySolitaireInfo(RaceInfoHeader *object, int flags) {
    object->dispatch = reinterpret_cast<const unsigned int *>(SolitaireInfoDispatch);
    destroyCarEquipments(reinterpret_cast<unsigned char *>(object) + 112, 2);
    destroyRaceInformation(object, flags);
}

RaceEntryBase *createSolitaireEntries() {
    return reinterpret_cast<RaceEntryBase *>(new RaceSolitaireEntry());
}

int solitaireInformationQuery8(const RaceSolitaireInformation *) { return 1; }

void applySolitaireEquipment(void *info, void *car) {
    unsigned char *c = reinterpret_cast<unsigned char *>(car);
    int idx = *reinterpret_cast<int *>(c + 0x14);
    unsigned char *src = reinterpret_cast<unsigned char *>(info) + 0x58;
    CarEquipmentState *dst = reinterpret_cast<CarEquipmentState *>(c + 0x20);
    copyEquipment(dst, reinterpret_cast<const CarEquipmentState *>(src + 0x18));
    reinterpret_cast<EquipmentSlot *>(dst)->id = idx ? 1 : 256;
    if (reinterpret_cast<EquipmentSlot *>(dst)->enabled != 0) {
        *reinterpret_cast<int *>(c + 0x20e8) = *reinterpret_cast<int *>(src + 0x10);
        *reinterpret_cast<int *>(c + 0x20e4) = *reinterpret_cast<int *>(src + 0x0c);
    }
    *reinterpret_cast<int *>(c + 0x20e0) = 0;
}

extern "C" void solitaireInitializeGrid(void) {
}

int RaceSolitaireInformation::selectCar(unsigned long id) {
    carId = id;
    EntryCarSpec *spec = &car;
    int result = spec->setCarId(id);
    spec->selected = EntrySelected;
    return result;
}

void RaceSolitaireInformation::selectColor(int index) {
    colorIndex = index;
    car.setColorIndex(index);
}

void PlayerInfoView::setSolitaireEquipment(CarEquipmentState equipment) {
    copyEquipment(&car, &equipment);
}

DEFINE_RACE_ALLOCATION(RaceSolitaire)

const char *RaceSolitaire::className() {
    return "RaceSolitaire";
}

RaceSolitaire *RaceSolitaire::create() {
    return new RaceSolitaire();
}

RaceSolitaire *RaceSolitaire::construct(void *memory) {
    return ::new (memory) RaceSolitaire();
}

SolitaireConstruction::SolitaireConstruction() : player(dispatch = reinterpret_cast<const unsigned int *>(SolitaireModeDispatch)) {
    controlRegistry.add(reinterpret_cast<Control *>(&player), 20);
    player.attach(0);
    current.prepare(1);
    player.setActive(&current);
    best.prepare(2);
    SolitaireRecordHeader *header = best.header();
    memset(header, 0, sizeof(*header));
    header->bestTime = 100 * 60 * 60 * 1000 - 1;
    player.setBest(&best);
    replay.attach(1);
    replay.enable();
    firstGhost.reset();
    firstGhost.enable();
    secondGhost.reset();
    secondGhost.enable();
#if GT3_REPLAY_FULL_CAR_SETTINGS
    memset(&firstCar, 0, sizeof(firstCar));
    memset(&secondCar, 0, sizeof(secondCar));
#endif
    recording = 1;
#if GT3_REPLAY_GHOST_TRANSMISSION
    replaySelected = 0;
#endif
    memory = 0;
    bytes = 0;
#if GT3_REPLAY_GHOST_TRANSMISSION
    display.status = 0;
#else
    replaySelected = 0;
#endif
    allocateGhostView();
}

extern "C" void destroySolitaireMode(void *object, int flags) {
    SolitaireGhostState *race = static_cast<SolitaireGhostState *>(object);
    race->dispatch = reinterpret_cast<const unsigned int *>(SolitaireModeDispatch);
    controlRegistry.remove(&race->inputs[0]);
    if (race->memory) {
        int blockSize = ModelBlockSize;
        raceModelArena.free(race->memory);
        raceModelArena.free(race->memory + blockSize);
        raceModelArena.free(race->memory + 2 * blockSize);
    }
    race->view.~GhostViewStorage();
    race->records[1].GhostRecordSlot::~GhostRecordSlot();
    race->records[0].GhostRecordSlot::~GhostRecordSlot();
    destroyRaceSplitDisplayRaw(race->display, 2);
    race->inputs[3].RaceInputHeader::~RaceInputHeader();
    race->inputs[2].RaceInputHeader::~RaceInputHeader();
    race->inputs[1].RaceInputHeader::~RaceInputHeader();
    race->inputs[0].RaceInputHeader::~RaceInputHeader();
    race_basic_dtor(race, 0);
    if (flags & 1)
        RaceSolitaire::operator delete(race, sizeof(RaceSolitaire));
}

void resetSolitaireGhost(void *obj) {
    resetReplayGhostState(static_cast<ReplayGhostOwner *>(obj)->ghost);
}

#if GT3_REPLAY_FULL_CAR_SETTINGS
ee_u64 solitaireMenuMemoryEu(unsigned int race) {
    return reinterpret_cast<int>(&reinterpret_cast<SolitaireGhostState *>(race)->view);
}
#elif GT3_REPLAY_GHOST_TRANSMISSION
ee_u64 solitaireMenuMemoryUs(unsigned int race) {
    return reinterpret_cast<int>(&reinterpret_cast<SolitaireGhostState *>(race)->view);
}
#else
ee_u64 solitaireMenuMemoryJp(unsigned int race) {
    return reinterpret_cast<int>(&reinterpret_cast<SolitaireGhostState *>(race)->view);
}
#endif

void SolitaireConstruction::allocateGhostView() {
    if (memory) return;
    unsigned char *first = static_cast<unsigned char *>(raceModelArena.alloc());
    unsigned char *low = first;
    unsigned char *second = static_cast<unsigned char *>(raceModelArena.alloc());
    unsigned char *third = static_cast<unsigned char *>(raceModelArena.alloc());
    orderBlocks(low, second);
    orderBlocks(low, third);
    orderBlocks(second, third);
    memory = low;
    bytes = GhostViewBlocks * ModelBlockSize;
    GhostViewStorage *storage = &view;
    storage->initialize(memory, bytes);
    resetSolitaireGhostWithStream(&firstGhost, storage->channels[0].stream);
    resetSolitaireGhostWithStream(&secondGhost, storage->channels[1].stream);
}

void updateSolitaireReplayState(void *race, int arg) {
    unsigned char *r = reinterpret_cast<unsigned char *>(race);
    void *view = *reinterpret_cast<void **>(r + 8);
    unsigned char *org = *reinterpret_cast<unsigned char **>(r + 4);
    *reinterpret_cast<int *>(org + 0x50) = 0;
    setRaceReplayViewStateArg(view, 0, arg);
    unsigned char *slot = reinterpret_cast<unsigned char *>(solitaireActiveReplayPtr(race));
    if (*reinterpret_cast<int *>(slot + 0x140) == 0) {
        setRaceReplayViewStateArg(view, 1, arg);
    }
}

#if GT3_REPLAY_FULL_CAR_SETTINGS
extern "C" void keepReplayDriver(SolitaireSessionState *race) {
    race->prepare();
    SolitaireGhost *replay = &race->replayGhosts[0];
    copyGhostRecord(&replay->recordData, &race->liveGhosts[0].recordData);
    replay->activeFlag = 0;
    race->rememberDriver();
}

void SolitaireSessionState::restoreDriverCarSettings() {
    ReplayCarRecord *car = organization->entryAt(0);
    car->setup.equipment = playerCar.equipment;
    car->setEngineCondition(playerCar.condition);
    car->setAutomatic(playerCar.automatic);
    car->setTireGrade(playerCar.tireGrade);
    car->setGhostOption(playerCar.ghostOption);
    car->setHuman(playerCar.human);
}

void SolitaireSessionState::applyReplayedCarSettings() {
    ReplayCarRecord *car = organization->entryAt(0);
    playerCar.equipment = car->setup.equipment;
    playerCar.condition = car->engineCondition();
    playerCar.automatic = car->isAutomatic();
    playerCar.tireGrade = car->fittedTireGrade();
    playerCar.ghostOption = car->hasGhostOption();
    playerCar.human = car->isHuman();
    car->setup.equipment = replayCar.equipment;
    car->setEngineCondition(replayCar.condition);
    car->setAutomatic(replayCar.automatic);
    car->setTireGrade(replayCar.tireGrade);
    car->setGhostOption(replayCar.ghostOption);
    car->setHuman(replayCar.human);
}
#else
void keepSolitaireRecord(SolitaireSessionState *race) {
    race->prepare();
    SolitaireGhost *replay = &race->replayGhosts[0];
    copyGhostRecord(&replay->recordData, &race->liveGhosts[0].recordData);
    replay->activeFlag = 0;
    race->rememberDriver();
}
#endif

void *solitaireActiveSlotPtr(void *race) {
    SolitaireRace *p = static_cast<SolitaireRace *>(race);
    if (p->replaySelect || p->org->replayActive)
        return &p->slotB;
    return &p->slotA;
}

void *solitaireActiveReplayPtr(void *race) {
    SolitaireRace *p = static_cast<SolitaireRace *>(race);
    if (p->replaySelect || p->org->replayActive)
        return p->slotB.replayState;
    return p->slotA.replayState;
}

void *solitaireSlotPtr(void *race) {
    SolitaireRace *p = static_cast<SolitaireRace *>(race);
    return p->org->replayActive ? &p->slotB : &p->slotA;
}

void *solitaireSlotById(void *race, int id) {
    switch (id) {
    case 256: return solitaireActiveSlotPtr(race);
    case 1: return solitaireActiveReplayPtr(race);
    default: return getDefaultRaceInput(race, id);
    }
}

extern const char solitaireLayoutName[] = "RACE_MODE_LOGGER";

void initializeSolitaire(void *race, int mode) {
    SolitaireSession *session = (SolitaireSession *)race;
    unsigned char *p = (unsigned char *)race;
    session->prepare();
    race_basic_init(race, mode);
    if (!session->mode) {
        resetGhostRecordSlot((unsigned int)&session->replaySelected - 100);
        resetGhostRecordSlot((unsigned int)&session->replaySelected - 196);
    }
    void *display = p + 0xcde0;
    ModeOrganization *organization = session->organization;
    int layout = findRaceLayout(raceModeDatabase, solitaireLayoutName);
    race_split_display_initialize(display, (int)organization, layout, 0);
    session->replayOption = 0;
}

void reportSolitaireGhosts(SolitaireSessionState *race) {
    setGhostLock(race->liveGhosts[0].entry(), race->mode);
    setGhostLock(race->replayGhosts[0].entry(), race->mode);
    SolitaireOrganization *organization = race->organization;
    SolitaireReport *report = race->report();
    report->markerCount = secondaryMarkerCount__C16RaceOrganization(organization);
    reinterpret_cast<SolitaireGhostRecords *>(solitaireActiveSlotPtr(race))->records = report->liveBest;
    SolitaireGhost *replay = static_cast<SolitaireGhost *>(solitaireActiveReplayPtr(race));
    setGhostLock(replay->entry(), 1);
    reinterpret_cast<SolitaireGhostRecords *>(replay)->records = report->replayBest;
    reinterpret_cast<RaceBase *>(race)->RaceBase::prepareGhosts();
    SolitaireConductor *conductor = race->conductor;
    if (conductor->finished())
        report->markerCount = conductor->markerCount();
}

void finishSolitaireGhostView(void *race) {
    closeGhostView(static_cast<RaceBase *>(race)->menuMemory());
}

void finalizeSolitaireRace(RaceSolitaire *race) {
    race_basic_finalize(race);
    unsigned char *data = reinterpret_cast<unsigned char *>(race);
    if (!*reinterpret_cast<int *>(data + 0x9784)) {
        const int offset = solitaireStatusOffset - 0xb8;
        reinterpret_cast<GhostBuffer *>(data + offset + 0x60)->finish();
        reinterpret_cast<GhostBuffer *>(data + offset)->finish();
    }
}

void startSolitaireSlotA(void *race, void *car) {
    saveRaceBaseReplay(race, car);
    static_cast<SolitaireCar *>(car)->started = 1;
}

void saveSolitaireGhostReplay(unsigned int race, unsigned int car) {
    saveSolitaireReplayBuffer(reinterpret_cast<SolitaireRace *>(race)->slotA.replayBuffer,
                              reinterpret_cast<SolitaireCar *>(car)->replayData, 1);
}

void saveTrialReplay(BattleReplayHost *race, BattleReplayFile *file) {
    unsigned char *base = reinterpret_cast<unsigned char *>(race);
    saveSolitaireReplayBuffer(base + 0xc984, file->payload, 1);
    markReady(reinterpret_cast<ReplaySlotStatus *>(base + 0xca08));
    race->refreshReplay();
}

void saveSolitaireSlotA(void *race, void *car) {
    SolitaireCar *c = static_cast<SolitaireCar *>(car);
    c->saved = 1;
    loadSolitaireReplayBuffer(static_cast<SolitaireRace *>(race)->slotA.replayBuffer, c, 1);
}

void resetSolitaireReplayA(void *race) {
    resetSolitaireReplayBuffer(static_cast<SolitaireRace *>(race)->slotA.replayBuffer, 1);
}

void startSolitaireSlotB(void *race, void *car) {
    saveRaceBaseGhostReplay(race, car);
    static_cast<SolitaireCar *>(car)->started = 1;
}

void commitSolitaireReplay(void *race, void *car) {
    ActiveReplaySlot *slot = static_cast<ActiveReplaySlot *>(solitaireActiveReplayPtr(race));
    saveSolitaireReplayBuffer(slot->ghost, static_cast<SolitaireCar *>(car)->replayData, 1);
    slot->state = 0;
}

void saveSolitaireSlotB(void *race, void *car) {
    unsigned char *c = reinterpret_cast<unsigned char *>(car);
    static_cast<SolitaireCar *>(car)->saved = 1;
    // Europe keeps the whole car setup with the replay, the US one option and Japan none.
#if GT3_REPLAY_FULL_CAR_SETTINGS
    const TrialRace *trial = reinterpret_cast<const TrialRace *>(race);
    *reinterpret_cast<TrialCarSpec *>(c + 0x518) = trial->car;
    *reinterpret_cast<TrialEquipment *>(c + 0x6e8) = trial->equipment;
    c[0x710] = trial->options[0];
    c[0x712] = trial->options[1];
    c[0x713] = trial->options[2];
    c[0x714] = trial->options[3];
#elif GT3_REPLAY_GHOST_TRANSMISSION
    c[0x710] = reinterpret_cast<unsigned char *>(race)[0x216e0];
#endif
    loadSolitaireReplayBuffer(static_cast<SolitaireRace *>(race)->slotB.replayBuffer, c, 1);
}

void resetSolitaireReplayB(void *race) {
    resetSolitaireReplayBuffer(static_cast<SolitaireRace *>(race)->slotB.replayBuffer, 1);
}

void dispatchReplayView(BattleReplayHost *race, int paired, void *view) {
    if (!paired) {
        race->singleView(view);
    } else {
        race->beginView(view);
        race->endView(view);
    }
}

void SolitaireRun::update(float delta) {
    if (fixedStep != 0.0f)
        delta = fixedStep;
    race_basic_update(this, delta);
    if (newlyPressed(input()) & GhostButton)
        showGhost = 1 - showGhost;
    race->updateStart();
    if (hud) {
        hud->setDriverIndex(driverIndex());
        hud->setViewMode(reinterpret_cast<RaceShotModeView *>(camera()->channels[0].view)->mode());
        hud->update();
    }
    race->drain();
    for (int i = 0; i < 2; ++i) {
        display.select(i);
        int driver = i;
        if (i >= race->entries->count)
            driver = -1;
        race_split_display_set_current_car(&display, driver);
        race_split_display_set_preview_car(&display, driver);
        race_split_display_set_view(&display, 1);
    }
    race_split_display_advance(&display);
    switch (mode) {
    case 0:
        if (recording()->finished)
            post__14RaceEventQueueiii(&race->queue, solitairePauseEvent, 0, 2);
        break;
    case 1:
        if (race->twoPlayers) {
            int recorded = recording()->finished;
            int played = playbackFinished();
            if (recorded && played)
                post__14RaceEventQueueiii(&race->queue, 1, 0, 0);
        } else {
            if (recording()->finished)
                post__14RaceEventQueueiii(&race->queue, 1, 0, 0);
        }
        break;
    case 2:
        break;
    }
}

void renderSolitaireOverlay(void *race, Surface *target) {
    SolitaireRaceOverlay *solitaire = (SolitaireRaceOverlay *)race;
    if (!solitaire->organization->splitActive) {
        race_basic_render_overlay(solitaire, (int)target);
    } else {
        Surface view;
        view = *target;

        SplitDisplay *split = &solitaire->split;
        int x = 0;
        for (int i = 0; i < 2; ++i, x += 560) {
            view.setViewport(x, 0, 640, 448);
            split->active = i;
            race_split_display_draw_active(split, (int)&view);
        }
    }
}

REGISTER_RACE_MODE(RaceSolitaire)

__asm__(".comm __ti13RaceSolitaire,12,8\n"
        ".comm __ti24RaceSolitaireInformation,12,8\n"
        ".comm __ti18RaceSolitaireEntry,12,8");

extern const VirtualSlot SolitaireModeDispatch[] = {
    VIRTUAL_SLOT(__tf13RaceSolitaire),
    VIRTUAL_SLOT(destroySolitaireMode),
    VIRTUAL_SLOT(update__8RaceBase),
    VIRTUAL_SLOT(drawRacePs2BaseFrame__FPvi),
    VIRTUAL_SLOT(prepareRacePs2BaseCourseFrame__FPv),
    VIRTUAL_SLOT(solitaireMenuMemory),
    VIRTUAL_SLOT(raceBaseDefaultQuery),
    VIRTUAL_SLOT(cameras__8RaceBase),
    VIRTUAL_SLOT(fillReplayHeader__12RecordedRaceP12ReplayHeader),
    VIRTUAL_SLOT(initializeSolitaire__FPvi),
    VIRTUAL_SLOT(reportSolitaireGhosts__FP21SolitaireSessionState),
    VIRTUAL_SLOT(replaySize__8RaceBase),
    VIRTUAL_SLOT(startSolitaireSlotA__FPvT0),
    VIRTUAL_SLOT(fillRaceReplaySummary),
    VIRTUAL_SLOT(saveTrialReplay__FP16BattleReplayHostP16BattleReplayFile),
    VIRTUAL_SLOT(saveSolitaireSlotA__FPvT0),
    VIRTUAL_SLOT(resetSolitaireReplayA__FPv),
    VIRTUAL_SLOT(ghostSize__8RaceBase),
    VIRTUAL_SLOT(startSolitaireSlotB__FPvT0),
    VIRTUAL_SLOT(fillTrialReplaySummary),
    VIRTUAL_SLOT(loadGhostCar__8RaceBasePv),
    VIRTUAL_SLOT(commitSolitaireReplay__FPvT0),
    VIRTUAL_SLOT(saveSolitaireSlotB__FPvT0),
    VIRTUAL_SLOT(resetSolitaireReplayB__FPv),
    VIRTUAL_SLOT(keepRaceRecord),
    VIRTUAL_SLOT(className__13RaceSolitaire),
    VIRTUAL_SLOT(solitaireSlotPtr__FPv),
    VIRTUAL_SLOT(solitaireSlotById__FPvi),
    VIRTUAL_SLOT(pollRaceScene__FPc),
    VIRTUAL_SLOT(update__12SolitaireRunf),
    VIRTUAL_SLOT(updateRacePs2BaseFrame__FPv),
    VIRTUAL_SLOT(race_basic_handle_pause__FPv),
    VIRTUAL_SLOT(racePs2BaseUpdateNoop),
    VIRTUAL_SLOT(postRaceFinishEvents__FPv),
    VIRTUAL_SLOT(requestRacePs2BaseStop__FPv),
    VIRTUAL_SLOT(stop__8RaceBasei),
    VIRTUAL_SLOT(finalizeSolitaireRace__FP13RaceSolitaire),
    VIRTUAL_SLOT(startRacePs2BaseSound__FPv),
    VIRTUAL_SLOT(pauseRacePs2BaseSound__FPv),
    VIRTUAL_SLOT(waitRaceFrame__FPv),
    VIRTUAL_SLOT(fitTires__8RaceBase),
    VIRTUAL_SLOT(racePlayerEntryLeafFlag__FUi),
    VIRTUAL_SLOT(runRace),
    VIRTUAL_SLOT(restartRacePs2BaseIfRequested__FPv),
    VIRTUAL_SLOT(racePs2BaseNoop),
    VIRTUAL_SLOT(drawScene__12RaceViewportP7Surface),
    VIRTUAL_SLOT(renderSolitaireOverlay__FPvP7Surface),
    VIRTUAL_SLOT(processBasicRaceCourse__FP9RaceBasicPv),
    VIRTUAL_SLOT(drawViewport__12RaceViewportP7Surfaceif),
    VIRTUAL_SLOT(drawRaceScene__FP13RaceSceneView),
    VIRTUAL_SLOT(drawShadows__15RaceScenePassesP7Surfacei),
    VIRTUAL_SLOT(drawCars__15RaceScenePassesP7Surfaceiif),
    VIRTUAL_SLOT(drawReflections__15RaceScenePassesP7Surface),
    VIRTUAL_SLOT(drawCarMeters__15RaceScenePasses),
    VIRTUAL_SLOT(drawMirror__10RaceMirrorP7Surfacei),
    CAR_FRAME_AND_FLARES_SLOTS,
    VIRTUAL_SLOT(finishSolitaireGhostView__FPv),
    VIRTUAL_SLOT(allocateGhostView__21SolitaireConstruction),
    VIRTUAL_SLOT(saveSolitaireGhostReplay__FUiUi),
    VIRTUAL_SLOT(dispatchReplayView__FP16BattleReplayHostiPv),
};

extern const VirtualSlot SolitaireInfoDispatch[] = {
    VIRTUAL_SLOT(__tf24RaceSolitaireInformation),
    VIRTUAL_SLOT(destroySolitaireInfo__FP14RaceInfoHeaderi),
    VIRTUAL_SLOT(getEventId__C15RaceInformation),
    VIRTUAL_SLOT(raceInformationResolvedId__FPv),
    VIRTUAL_SLOT(setRaceInformationOverrideId__FPvUl),
    VIRTUAL_SLOT(createSolitaireEntries__Fv),
    VIRTUAL_SLOT(informationLastQuery),
    VIRTUAL_SLOT(secondOverride__C15RaceInformation),
    VIRTUAL_SLOT(raceInfoSetWord48__FUiUi),
    VIRTUAL_SLOT(solitaireInformationQuery8__FPC24RaceSolitaireInformation),
    VIRTUAL_SLOT(raceInformationQuery9__FPC15RaceInformation),
    VIRTUAL_SLOT(applySolitaireEquipment__FPvT0),
    VIRTUAL_SLOT(solitaireInitializeGrid),
    VIRTUAL_SLOT(choosePresets__14PresetSelectorP10PresetRacePii),
    VIRTUAL_SLOT(chooseRange__14PresetSelectorP10PresetRaceii),
    VIRTUAL_SLOT(identityRaceInformation),
};

extern "C" {
void slot___tf18RaceSolitaireEntry() __asm__("__tf18RaceSolitaireEntry");
void slot_destroySolitaireEntry() __asm__("destroySolitaireEntry");
void slot_createEntry__13RaceEntryBase() __asm__("createEntry__13RaceEntryBase");
void slot_raceEntryBaseReady__Fv() __asm__("raceEntryBaseReady__Fv");
void slot_add__13RaceEntryBaseP12RaceEntryCar() __asm__("add__13RaceEntryBaseP12RaceEntryCar");
void slot_selectSlot__19SolitaireEntryStatei() __asm__("selectSlot__19SolitaireEntryStatei");

extern const SolitaireEntryDispatchBlock solitaireEntryDispatch __attribute__((aligned(8))) = {
    {
        VIRTUAL_SLOT(__tf18RaceSolitaireEntry),
        VIRTUAL_SLOT(destroySolitaireEntry),
        VIRTUAL_SLOT(createEntry__13RaceEntryBase),
        VIRTUAL_SLOT(raceEntryBaseReady__Fv),
        VIRTUAL_SLOT(add__13RaceEntryBaseP12RaceEntryCar),
        VIRTUAL_SLOT(selectSlot__19SolitaireEntryStatei),
    },
    "13RaceSolitaire",
    "24RaceSolitaireInformation",
    "18RaceSolitaireEntry",
    "11RaceMiniMap",
    "21RaceOnboardSpeedmeter",
    "20RaceRemoteTachometer",
    "21RaceOnboardTachometer",
    "13RaceMeterBase",
    "14RaceCameraBase",
    "20RaceValueDisplayBase",
    "15RaceDisplayBase",
    "t9UnitArena1Ui64",
};
}
