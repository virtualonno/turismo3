#ifdef __GNUG__
#pragma implementation "machine_test_state.h"
#endif
#include <new>
#include "gt3/edition.h"
#include "core/garage/car_color_database.h"
#include "core/race/machine_test_state.h"
#include "core/race/paused_mode_common.h"
#include "core/race/player_equipment_view.h"
#include "core/race/race_entry.h"
#include "core/race/race_info_header.h"
#include "core/race/race_info_players.h"
#include "core/race/race_information_slots.h"
#include "core/race/race_mode_helpers.h"
#include "core/race/race_mode_layout.h"
#include "core/race/race_mode_registry.h"
#include "core/race/race_mode_slots.h"
#include "core/race/race_result_slots.h"
#include "core/race/solitaire_state.h"
#include "core/system/virtual_slot.h"
#include "game/RaceEntryPS2.h"
#include "race_allocation.h"
#include "race_modes.h"
#include "race_organization.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/hud/race_display_types.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/retry_pause.h"
#include "core/race/replay_pause.h"
#include "core/race/result_bars.h"
#include "core/race/machine_test_information.h"
#include "race_result.h"

struct CarPhysics;
struct DisplayHeader;

extern signed char raceDisplayMode;
extern DisplayHeader *constructRaceDisplay(DisplayHeader *) __asm__("__11RaceDisplay");
extern void destroyRaceDisplay(DisplayHeader *, int) __asm__("_$_11RaceDisplay");
extern void race_basic_set_display(void *, void *);
extern void initializeSolitaire(void *race, int mode);
extern void race_basic_set_pause_obj(void *race, unsigned char *pause);
extern void race_basic_set_result_obj(void *race, unsigned char *result);
extern void finalizeSolitaireRace(RaceSolitaire *race);
extern void updateRecordOverlay(void *overlay, void *org);
extern void race_basic_set_paused(void *, int);
extern void *solitaireActiveSlotPtr(void *mode);
extern void setPitRequest(CarPhysics *car, int request);

extern "C" {
extern const VirtualSlot entryTable[] __asm__("_vt$17ResultMachineTest");
void destroyRaceInformation(RaceInfoHeader *info, int flags);
void destroyCarEquipments(void *equipment, int flags);
void constructRacePauseWithRetryRaw(void *) __asm__("__18RacePauseWithRetry");
void destroyRacePauseWithRetryRaw(void *, int) __asm__("_$_18RacePauseWithRetry");
void constructDynamicsConductorMachineTestRaw(void *) __asm__("__28DynamicsConductorMachineTest");
void finishGhostEntryRaw(void *) __asm__("finish__10GhostEntry");
void race_basic_set_display_layout__FPv(void *race, const char *layout);
unsigned long carDatabaseKey(const char *name);
}

struct MachineTestInfo : InfoLifetime {
    const unsigned int *dispatch;
    int state[2];
    PlayerEquipment equipment;

    MachineTestInfo();
};

extern const VirtualSlot MachineTestModeDispatch[];
extern const VirtualSlot MachineTestInfoDispatch[];

inline RetryModePause::RetryModePause() { constructRacePauseWithRetryRaw(this); }
inline RetryModePause::~RetryModePause() { destroyRacePauseWithRetryRaw(this, 0); }
inline MachineResults::MachineResults() {
    dispatch = reinterpret_cast<const int *>(entryTable);
    rank = 0;
}
inline MachineModeDisplay::MachineModeDisplay() {
    constructRaceDisplay(reinterpret_cast<DisplayHeader *>(this));
}
inline MachineModeDisplay::~MachineModeDisplay() {
    destroyRaceDisplay(reinterpret_cast<DisplayHeader *>(this), 0);
}
inline MachineDynamics::MachineDynamics() { constructDynamicsConductorMachineTestRaw(this); }

void restartMachineTest(PausedMode *mode);

__asm__(".comm __ti15RaceMachineTest,12,8");

MachineTestInfo::MachineTestInfo() : dispatch(reinterpret_cast<const unsigned int *>(MachineTestInfoDispatch)) {
    state[1] = 0;
    category = MachineTestCategory;
}

void destroyMachineTestInfo(RaceInfoHeader *object, int flags) {
    object->dispatch = reinterpret_cast<const unsigned int *>(MachineTestInfoDispatch);
    destroyCarEquipments(reinterpret_cast<unsigned char *>(object) + 96, 2);
    destroyRaceInformation(object, flags);
}

RaceEntryBase *createMachineTestEntries() {
    return new RaceEntryPS2();
}

void applyMachineTestEquipment(void *info, void *car) {
    unsigned char *c = reinterpret_cast<unsigned char *>(car);
    int idx = *reinterpret_cast<int *>(c + 0x14);
    CarEquipmentState *dst = reinterpret_cast<CarEquipmentState *>(c + 0x20);
    copyEquipment(dst, reinterpret_cast<const CarEquipmentState *>(reinterpret_cast<unsigned char *>(info) + 0x60));
    reinterpret_cast<EquipmentSlot *>(dst)->id = idx + 256;
    *reinterpret_cast<int *>(c + 0x20e0) = 0;
}

// A machine test has one car, so there is no grid to arrange.
static void initializeTestGrid(const RaceMachineTestInformation *, RaceOrganization *) {}

void RaceMachineTestInformation::setCar(const CarEquipmentState *equipment) {
    copyEquipment(reinterpret_cast<CarEquipmentState *>(&car), equipment);
}

void RaceMachineTestInformation::selectCar(unsigned long id) {
    car.setCarId(id);
    car.setColorId(g_carColorDatabase.getColorId(car.carId(), 0));
}

DEFINE_RACE_ALLOCATION(RaceMachineTest)

const char *RaceMachineTest::className() {
    return "RaceMachineTest";
}

RaceMachineTest *RaceMachineTest::create() {
    return new RaceMachineTest(0);
}

RaceMachineTest *RaceMachineTest::construct(void *memory) {
    return ::new (memory) RaceMachineTest(0);
}

RaceMachineTest::RaceMachineTest(int mode)
    : grid((dispatch = reinterpret_cast<const unsigned int *>(MachineTestModeDispatch), flags = mode, dispatch)) {
    race_basic_set_display(this, &display);
    conductor = &dynamics;
}

void destroyMachineTestMode(void *race, int flags) {
    MachineTestState *state = static_cast<MachineTestState *>(race);
    state->vtable = MachineTestModeDispatch;
    destroyRaceDisplay(reinterpret_cast<DisplayHeader *>(state->replayPause + sizeof(ReplayPause)), 2);
    reinterpret_cast<ReplayPause *>(state->replayPause)->ReplayPause::~ReplayPause();
    reinterpret_cast<RacePauseWithRetry *>(state->pause)->RacePauseWithRetry::~RacePauseWithRetry();
    unsigned char *resource = state->result;
    reinterpret_cast<ResultBaseDispatchHeader *>(resource)->dispatch = RaceResultBaseDispatch;
    destroySolitaireMode(state, 0);
    if (flags & 1)
        RaceMachineTest::operator delete(state, sizeof(RaceMachineTest));
}

REGISTER_RACE_MODE(RaceMachineTest)

// The top speed and 0-400 m tests share everything but their display layout.
void setupMachineTest(void *context, int mode) {
    MachineTestState *race = static_cast<MachineTestState *>(context);
    race->finished = 0;
    unsigned long key = race->organization->carKey;
    int maximumSpeed = key == carDatabaseKey("MMAX");
    race_basic_set_display_layout__FPv(race, maximumSpeed ? "RACE_MODE_MAX_SPEED_CHALLENGE" : "RACE_MODE_0_400");
    ResultMachineTest *result = reinterpret_cast<ResultMachineTest *>(race->result);
    result->setTest(race->test);
    initializeSolitaire(race, mode);
    if (mode != 1) {
        race_basic_set_pause_obj(race, race->pause);
        race_basic_set_result_obj(race, race->result);
    } else {
        unsigned char *pause = race->replayPause;
        reinterpret_cast<ReplayPause *>(pause)->attach(reinterpret_cast<RaceOrganization *>(race->organization));
        race_basic_set_pause_obj(race, pause);
        race_basic_set_result_obj(race, 0);
    }
}

void finalizeMachineTestRace(RaceMachineTest *race) {
    finalizeSolitaireRace(race);
}

void updateMachineTestRecordView(void *race) {
    SolitaireRace *p = static_cast<SolitaireRace *>(race);
    updateRecordOverlay(p->recordOverlay, p->org);
}

struct MachineTestPauseMenu {
    int elapsed, timeout;
    virtual ~MachineTestPauseMenu();
    virtual void reset();
    virtual int update(void *view, void *org);
};

void handleMachineTestPause(PausedMode *mode) {
    MachineTestPauseMenu *menu = reinterpret_cast<MachineTestPauseMenu *>(mode->menu);
    switch (menu->update(mode->view(), mode->org)) {
    case 2:
        mode->change(3);
        break;
    case 4:
        restartMachineTest(mode);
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

void restartMachineTest(PausedMode *mode) {
    MachineTestOrg *org = mode->org;
    MachineTestCarView *car = org->entry->entries[0]->car;
    if (mode->subMode == 2 && !mode->stopped && !mode->finished && car->speed > 1.0f && !car->onTrack) {
        mode->stopped = 1;
        org->queue.post(5, 0, 0);
        setPitRequest(reinterpret_cast<CarPhysics *>(car), 3);
        reinterpret_cast<SolitaireGhost *>(solitaireActiveSlotPtr(mode))->recordData.buffer.finish();
        finishGhostEntryRaw(solitaireActiveSlotPtr(mode));
        raceDisplayMode = 3;
        // US/EU clear the HUD overlay and shorten the result delay on an early test finish.
#if GT3_EXTENDED_PHYSICS
        mode->display.clearOverlay();
        mode->result.shortenDelay();
#endif
    } else {
        mode->change(2);
    }
}

extern const VirtualSlot MachineTestModeDispatch[] = {
    VIRTUAL_SLOT(__tf15RaceMachineTest),
    VIRTUAL_SLOT(destroyMachineTestMode__FPvi),
    VIRTUAL_SLOT(update__8RaceBase),
    VIRTUAL_SLOT(drawRacePs2BaseFrame__FPvi),
    VIRTUAL_SLOT(prepareRacePs2BaseCourseFrame__FPv),
    VIRTUAL_SLOT(solitaireMenuMemory),
    VIRTUAL_SLOT(raceBaseDefaultQuery),
    VIRTUAL_SLOT(cameras__8RaceBase),
    VIRTUAL_SLOT(fillReplayHeader__12RecordedRaceP12ReplayHeader),
    VIRTUAL_SLOT(setupMachineTest__FPvi),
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
    VIRTUAL_SLOT(className__15RaceMachineTest),
    VIRTUAL_SLOT(solitaireSlotPtr__FPv),
    VIRTUAL_SLOT(solitaireSlotById__FPvi),
    VIRTUAL_SLOT(pollRaceScene__FPc),
    VIRTUAL_SLOT(update__12SolitaireRunf),
    VIRTUAL_SLOT(updateRacePs2BaseFrame__FPv),
    VIRTUAL_SLOT(handleMachineTestPause__FP10PausedMode),
    VIRTUAL_SLOT(racePs2BaseUpdateNoop),
    VIRTUAL_SLOT(postRaceFinishEvents__FPv),
    VIRTUAL_SLOT(requestRacePs2BaseStop__FPv),
    VIRTUAL_SLOT(stop__8RaceBasei),
    VIRTUAL_SLOT(finalizeMachineTestRace__FP15RaceMachineTest),
    VIRTUAL_SLOT(startRacePs2BaseSound__FPv),
    VIRTUAL_SLOT(pauseRacePs2BaseSound__FPv),
    VIRTUAL_SLOT(waitRaceFrame__FPv),
    VIRTUAL_SLOT(fitTires__8RaceBase),
    VIRTUAL_SLOT(racePlayerEntryLeafFlag__FUi),
    VIRTUAL_SLOT(runRace),
    VIRTUAL_SLOT(restartRacePs2BaseIfRequested__FPv),
    VIRTUAL_SLOT(updateMachineTestRecordView__FPv),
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

extern const VirtualSlot MachineTestInfoDispatch[] = {
    VIRTUAL_SLOT(__tf26RaceMachineTestInformation),
    VIRTUAL_SLOT(destroyMachineTestInfo__FP14RaceInfoHeaderi),
    VIRTUAL_SLOT(getEventId__C15RaceInformation),
    VIRTUAL_SLOT(raceInformationResolvedId__FPv),
    VIRTUAL_SLOT(setRaceInformationOverrideId__FPvUl),
    VIRTUAL_SLOT(createMachineTestEntries__Fv),
    VIRTUAL_SLOT(informationLastQuery),
    VIRTUAL_SLOT(secondOverride__C15RaceInformation),
    VIRTUAL_SLOT(raceInfoSetWord48__FUiUi),
    VIRTUAL_SLOT(getEntryLimit__C15RaceInformation),
    VIRTUAL_SLOT(raceInformationQuery9__FPC15RaceInformation),
    VIRTUAL_SLOT(applyMachineTestEquipment__FPvT0),
    { 0, 0, reinterpret_cast<void (*)()>(initializeTestGrid) },
    VIRTUAL_SLOT(choosePresets__14PresetSelectorP10PresetRacePii),
    VIRTUAL_SLOT(chooseRange__14PresetSelectorP10PresetRaceii),
    VIRTUAL_SLOT(identityRaceInformation),
};

#define RACE_MACHINE_TEST_OWNER
#include "core/race/machine_test_state.h"
