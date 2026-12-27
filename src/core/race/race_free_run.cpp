#include <new>
#include "gt3/compiler.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"
#include "core/hud/examination_display_common.h"
#include "core/race/paused_mode_common.h"
#include "core/race/race_info_header.h"
#include "core/race/race_information_slots.h"
#include "core/race/race_mode_helpers.h"
#include "core/race/race_mode_layout.h"
#include "core/race/race_mode_registry.h"
#include "core/race/race_mode_setup.h"
#include "core/race/race_mode_slots.h"
#include "core/race/race_result_slots.h"
#include "core/race/replay_header.h"
#include "core/race/solitaire_state.h"
#include "core/system/virtual_slot.h"
#include "race_allocation.h"
#include "race_modes.h"
#include "race_result.h"
#include "core/menu/operator_base.h"
#include "core/hud/race_display_types.h"
#include "core/system/unit_arena.h"
extern UnitArena<64> raceModelArena;
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/race_pause.h"
#include "core/race/replay_pause.h"
#include "core/race/result_bars.h"
#include "core/hud/race_message_clear.h"

struct CarPhysics;

extern signed char raceDisplayMode;
extern const VirtualSlot FreeRunDisplayDispatch[];
extern const VirtualSlot FreeRunResultDispatch[] __asm__("_vt$13ResultFreeRun");

extern DisplayHeader *constructFreeRunDisplay(DisplayHeader *object);
extern void destroySolitaireInfo(RaceInfoHeader *object, int flags);
extern void race_basic_set_display(void *race, void *display);
extern void initializeSolitaire(void *race, int mode);
extern void *solitaireActiveSlotPtr(void *race);
extern void *solitaireActiveReplayPtr(void *race);
extern void finishSolitaireGhostView(void *race);
extern void setRaceReplayViewState(void *data, int car);
extern void resetReplaySlot(GhostRecordSlot *slot, int index);
extern void copyGhostFrames(GhostRecordSlot *out, GhostRecordSlot *in);
extern void saveSolitaireReplayBuffer(void *, void *, int);
extern void race_basic_set_paused(void *object, int enable);
extern void setPitRequest(CarPhysics *car, int request);

extern "C" {
RaceInfoHeader *constructSolitaireInfoRaw(RaceInfoHeader *object) __asm__("__13SolitaireInfo");
void race_basic_set_display_layout__FPv(void *, const char *);
void constructDynamicsConductorFreeRunRaw(void *) __asm__("__24DynamicsConductorFreeRun");
void destroyReplayPauseRaw(void *, int) __asm__("_$_11ReplayPause");
void destroyRacePauseRaw(void *, int) __asm__("_$_9RacePause");
void finishGhostEntryRaw(void *) __asm__("finish__10GhostEntry");
int getLapCount(CarPhysics *car);
void __rtti_si(void *, const char *, void *);
void *raceSolitaireTypeInfo() __asm__("__tf13RaceSolitaire");
void *raceSolitaireInfoTypeInfo() __asm__("__tf24RaceSolitaireInformation");
extern int raceSolitaireTypeInfoObj[3] __asm__("__ti13RaceSolitaire");
extern int raceSolitaireInfoTypeInfoObj[3] __asm__("__ti24RaceSolitaireInformation");
}

enum {
    solitaireSize = GT3_SOLITAIRE_MODE_SIZE,
    restartOffset = GT3_SOLITAIRE_RESTART_OFFSET
};

struct FreeRunRestartLayout {
    unsigned char pad00[restartOffset];
    int restartFlag;
};

struct FreeRunEquipment {
    unsigned long words[464 / sizeof(unsigned long)];
};

struct FreeRunDriver {
    unsigned char links[32];
    FreeRunEquipment equipment;
    unsigned char raceData[0x20e4 - 32 - sizeof(FreeRunEquipment)];
    int options[REPLAY_DRIVER_OPTIONS];
    unsigned char reserved[12];
    ReplayGridSettings grid;
};

struct FreeRunDriverList {
    int count, capacity;
    FreeRunDriver **drivers;
};

struct FreeRunOrganization {
    RecordedRaceSettings settings;
    FreeRunDriverList *entries;
};

struct FreeRunInput {
    Control control;
    GhostRecordSlot recordData;
    GhostRecordSlot *bestRecord;
    GhostRecordSlot *activeRecord;
    int field12c;
    int locked;
    unsigned char pad1[8];
    int enabled;
    int activeFlag;
    int reserved;
};

struct FreeRunReplay {
    void *dispatch;
    FreeRunOrganization *organization;
    unsigned char race[0xc8c0 - 8];
    FreeRunInput inputs[4];
    unsigned char display[0x218e0 - 0xc8c0 - 4 * sizeof(FreeRunInput)];
    FreeRunEquipment equipment;
    ReplayGridSettings grid;
    int automatic, tireGrade, ghost, human;
};

struct FreeRunPauseState : PausedModeDispatch {
    MachineTestOrg *org;
    unsigned char race[0x9784 - 8];
    int finished;
    unsigned char freeRun[MT_MODE_OFF(0x3a874, 0x31860, 0x3ac74) - 0x9788];
    int stopped;
};

struct RaceFreeRunRtti {
    static void *infoTypeInfo() __asm__("__tf22RaceFreeRunInformation");
    static void *modeTypeInfo() __asm__("__tf11RaceFreeRun");
};

extern const VirtualSlot FreeRunModeDispatch[];
extern const VirtualSlot FreeRunInfoDispatch[];

inline FreeRunResults::FreeRunResults(const unsigned int *) {
    state = 0;
    timer = 0;
    dispatch = reinterpret_cast<const unsigned int *>(FreeRunResultDispatch);
}
inline FreeRunResults::~FreeRunResults() {
    dispatch = reinterpret_cast<const unsigned int *>(RaceResultBaseDispatch);
}
inline FreeRunModeDisplay::FreeRunModeDisplay() {
    constructFreeRunDisplay(reinterpret_cast<DisplayHeader *>(this));
}
inline FreeRunModeDisplay::~FreeRunModeDisplay() {
    dispatch = reinterpret_cast<const int *>(FreeRunDisplayDispatch);
    destroyRaceDisplay(reinterpret_cast<DisplayHeader *>(this), 0);
}
inline FreeRunDynamics::FreeRunDynamics() { constructDynamicsConductorFreeRunRaw(this); }

void restartFreeRun(PausedMode *mode);

__asm__(".comm __ti11RaceFreeRun,12,8");

extern int raceFreeRunTypeInfoObj[3] __asm__("__ti11RaceFreeRun");
__asm__(".comm __ti22RaceFreeRunInformation,12,8");

extern int raceFreeRunInfoTypeInfoObj[3] __asm__("__ti22RaceFreeRunInformation");

RaceInfoHeader *constructFreeRunInfo(RaceInfoHeader *object) {
    constructSolitaireInfoRaw(object);
    object->dispatch = reinterpret_cast<const unsigned int *>(FreeRunInfoDispatch);
    return object;
}

void destroyFreeRunInfo(RaceInfoHeader *object, int flags) {
    object->dispatch = reinterpret_cast<const unsigned int *>(FreeRunInfoDispatch);
    destroySolitaireInfo(object, flags);
}

ee_u64 freeRunEntryLimit(void) {
    return 2;
}

DEFINE_RACE_ALLOCATION(RaceFreeRun)

const char *RaceFreeRun::className() {
    return "RaceFreeRun";
}

RaceFreeRun *RaceFreeRun::create() {
    return new RaceFreeRun(0);
}

RaceFreeRun *RaceFreeRun::construct(void *memory) {
    return ::new (memory) RaceFreeRun(0);
}

RaceFreeRun::RaceFreeRun(const char *courseName)
    : results(dispatch = reinterpret_cast<const unsigned int *>(FreeRunModeDispatch)) {
    race_basic_set_display_layout__FPv(this, "RACE_MODE_TIME_ATTACK");
    race_basic_set_display(this, &display);
    ghostSlot(1)->playback();
    ghostSlot(2)->playback();
    ghostSlot(3)->playback();
    conductor = &dynamics;
    results.setCourseName(courseName);
}

void destroyFreeRunMode(void *race, int flags) {
    unsigned char *p = (unsigned char *)race;
    reinterpret_cast<ModeDispatchHeader *>(p)->dispatch = FreeRunModeDispatch;
    unsigned char *display = p + sizeof(RaceSolitaire) + 0x84c;
    reinterpret_cast<ModeDispatchHeader *>(display)->dispatch = FreeRunDisplayDispatch;
    destroyRaceDisplay((DisplayHeader *)display, 2);
    destroyReplayPauseRaw(p + sizeof(RaceSolitaire) + 0x30c, 2);
    destroyRacePauseRaw(p + sizeof(RaceSolitaire) + 0x60, 2);
    unsigned char *results = p + sizeof(RaceSolitaire);
    reinterpret_cast<ResultBaseDispatchHeader *>(results)->dispatch = RaceResultBaseDispatch;
    destroySolitaireMode(p, 0);
    if (flags & 1)
        RaceFreeRun::operator delete(p, sizeof(RaceFreeRun));
}

void setupFreeRun(void *race, int mode) {
    unsigned char *p = (unsigned char *)race;
    SolitaireSession *session = (SolitaireSession *)p;
    reinterpret_cast<FreeRunRestartLayout *>(p)->restartFlag = 0;
    initializeSolitaire(p, mode);
    ModeOrganization *organization = session->organization;
    SolitaireGhost *entry = (SolitaireGhost *)solitaireActiveReplayPtr(p);
    if (entry->activeFlag) resetReplaySlot(&entry->recordData, 0);
    if (mode != 1) {
        race_basic_set_pause_obj(p, p + (solitaireSize + 0x60));
        race_basic_set_result_obj(p, p + solitaireSize);
    } else {
        useReplayPause(p, p + (solitaireSize + 0x30c), organization);
        if (session->replaySelected && !organization->playback) {
            session->playReplay();
            organization->time = -1;
        }
    }
}

void finishFreeRunReplay(void *race) {
    finishSolitaireGhostView(race);
    void *view = *reinterpret_cast<void **>(reinterpret_cast<unsigned char *>(race) + 8);
    setRaceReplayViewState(view, 0);
    unsigned char *slot = reinterpret_cast<unsigned char *>(solitaireActiveReplayPtr(race));
    if (*reinterpret_cast<int *>(slot + 0x140) == 0) {
        setRaceReplayViewState(*reinterpret_cast<void **>(reinterpret_cast<unsigned char *>(race) + 8), 1);
    }
}

// EU snapshots the full car equipment and grid settings alongside the replay frames; US/JP keep the compact solitaire frames.
#if GT3_REPLAY_FULL_CAR_SETTINGS
void snapshotFreeRunReplay(FreeRunReplay *race) {
    FreeRunInput *target = &race->inputs[2];
    resetReplaySlot(&target->recordData, 0);
    FreeRunInput *source = &race->inputs[0];
    copyGhostFrames(&target->recordData, source->bestRecord);
    target->activeFlag = 0;
    if (race->organization) {
        FreeRunDriver *driver = race->organization->entries->drivers[0];
        const FreeRunDriver *car = driver;
        race->equipment = car->equipment;
        race->grid = car->grid;
        int human = driver->options[REPLAY_DRIVER_HUMAN];
        race->automatic = driver->options[REPLAY_DRIVER_AUTOMATIC];
        int tireGrade = driver->options[REPLAY_DRIVER_TIRE_GRADE];
        int ghost = driver->options[REPLAY_DRIVER_GHOST];
        race->tireGrade = tireGrade;
        race->ghost = ghost;
        race->human = human;
    }
}
#else
void keepSolitaireFrames(SolitaireSessionState *race) {
    SolitaireGhost *replay = &race->replayGhosts[0];
    resetReplaySlot(&replay->recordData, 0);
    SolitaireGhost *live = &race->liveGhosts[0];
    copyGhostFrames(&replay->recordData, live->bestRecord);
    replay->activeFlag = 0;
    race->rememberDriver();
}
#endif

void commitFreeRunReplay(void *race, void *car) {
    ActiveReplaySlot *slot = static_cast<ActiveReplaySlot *>(solitaireActiveReplayPtr(race));
    saveSolitaireReplayBuffer(slot->ghost, static_cast<SolitaireCar *>(car)->replayData, 0);
    slot->state = 0;
}

void saveFreeRunReplay(SolitaireSession *session, int mode, unsigned char *file) {
    session->prepare();
    if (!mode) {
        session->replaySelected = 1;
        SolitaireGhost *entry = reinterpret_cast<SolitaireGhost *>(session->replayEntry);
        saveSolitaireReplayBuffer(&entry->recordData, file + 0x191c, 0);
        entry->activeFlag = 0;
    } else {
        session->prepareReplay(file);
        session->saveReplay(file);
    }
}

void handleFreeRunPause(PausedMode *mode) {
    PauseMenuView *menu = mode->menu;
    const VirtualSlot &slot = menu->vtable[3];
    switch (reinterpret_cast<int (*)(void *, void *, void *)>(slot.function)(
                reinterpret_cast<char *>(menu) + slot.adjust, mode->view(), mode->org)) {
    case 2:
        mode->change(3);
        break;
    case 4:
        restartFreeRun(mode);
        // fall through
    case 3:
        race_basic_set_paused(mode, 0);
        mode->resume();
        break;
    case 5:
        mode->change(4);
        break;
    }
}

void restartFreeRun(PausedMode *mode) {
    FreeRunPauseState *run = reinterpret_cast<FreeRunPauseState *>(mode);
    MachineTestOrg *org = run->org;
    CarPhysics *car = reinterpret_cast<CarPhysics *>(org->entry->entries[0]->car);
    if (run->stopped || run->finished || getLapCount(car) < 2) {
        run->change(2);
    } else {
        run->stopped = 1;
        org->queue.post(5, 0, 0);
        setPitRequest(car, 4);
        reinterpret_cast<SolitaireGhost *>(solitaireActiveSlotPtr(run))->recordData.buffer.finish();
        finishGhostEntryRaw(solitaireActiveSlotPtr(run));
        raceDisplayMode = 3;
    }
}

REGISTER_RACE_MODE(RaceFreeRun)

extern const VirtualSlot FreeRunModeDispatch[] = {
    { 0, 0, reinterpret_cast<void (*)()>(RaceFreeRunRtti::modeTypeInfo) },
    VIRTUAL_SLOT(destroyFreeRunMode__FPvi),
    VIRTUAL_SLOT(update__8RaceBase),
    VIRTUAL_SLOT(drawRacePs2BaseFrame__FPvi),
    VIRTUAL_SLOT(prepareRacePs2BaseCourseFrame__FPv),
    VIRTUAL_SLOT(solitaireMenuMemory),
    VIRTUAL_SLOT(raceBaseDefaultQuery),
    VIRTUAL_SLOT(cameras__8RaceBase),
    VIRTUAL_SLOT(fillReplayHeader__12RecordedRaceP12ReplayHeader),
    VIRTUAL_SLOT(setupFreeRun__FPvi),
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
    VIRTUAL_SLOT(commitFreeRunReplay__FPvT0),
    VIRTUAL_SLOT(saveSolitaireSlotB__FPvT0),
    VIRTUAL_SLOT(resetSolitaireReplayB__FPv),
    VIRTUAL_SLOT(keepFreeRunReplay),
    VIRTUAL_SLOT(className__11RaceFreeRun),
    VIRTUAL_SLOT(solitaireSlotPtr__FPv),
    VIRTUAL_SLOT(solitaireSlotById__FPvi),
    VIRTUAL_SLOT(pollRaceScene__FPc),
    VIRTUAL_SLOT(update__12SolitaireRunf),
    VIRTUAL_SLOT(updateRacePs2BaseFrame__FPv),
    VIRTUAL_SLOT(handleFreeRunPause__FP10PausedMode),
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
    VIRTUAL_SLOT(finishFreeRunReplay__FPv),
    VIRTUAL_SLOT(allocateGhostView__21SolitaireConstruction),
    VIRTUAL_SLOT(saveSolitaireGhostReplay__FUiUi),
    VIRTUAL_SLOT(saveFreeRunReplay__FP16SolitaireSessioniPUc),
};

extern const VirtualSlot FreeRunInfoDispatch[] = {
    { 0, 0, reinterpret_cast<void (*)()>(RaceFreeRunRtti::infoTypeInfo) },
    VIRTUAL_SLOT(destroyFreeRunInfo__FP14RaceInfoHeaderi),
    VIRTUAL_SLOT(getEventId__C15RaceInformation),
    VIRTUAL_SLOT(raceInformationResolvedId__FPv),
    VIRTUAL_SLOT(setRaceInformationOverrideId__FPvUl),
    VIRTUAL_SLOT(createSolitaireEntries__Fv),
    VIRTUAL_SLOT(informationLastQuery),
    VIRTUAL_SLOT(secondOverride__C15RaceInformation),
    VIRTUAL_SLOT(raceInfoSetWord48__FUiUi),
    VIRTUAL_SLOT(freeRunEntryLimit__Fv),
    VIRTUAL_SLOT(raceInformationQuery9__FPC15RaceInformation),
    VIRTUAL_SLOT(applySolitaireEquipment__FPvT0),
    VIRTUAL_SLOT(solitaireInitializeGrid),
    VIRTUAL_SLOT(choosePresets__14PresetSelectorP10PresetRacePii),
    VIRTUAL_SLOT(chooseRange__14PresetSelectorP10PresetRaceii),
    VIRTUAL_SLOT(identityRaceInformation),
};

static inline const char *raceFreeRunRttiName() {
    return "11RaceFreeRun";
}

inline void *RaceFreeRunRtti::infoTypeInfo() {
    if (!raceFreeRunInfoTypeInfoObj[0]) {
        raceSolitaireInfoTypeInfo();
        __rtti_si(raceFreeRunInfoTypeInfoObj, "22RaceFreeRunInformation", raceSolitaireInfoTypeInfoObj);
    }
    return raceFreeRunInfoTypeInfoObj;
}

inline void *RaceFreeRunRtti::modeTypeInfo() {
    if (!raceFreeRunTypeInfoObj[0]) {
        raceSolitaireTypeInfo();
        __rtti_si(raceFreeRunTypeInfoObj, raceFreeRunRttiName(), raceSolitaireTypeInfoObj);
    }
    return raceFreeRunTypeInfoObj;
}
