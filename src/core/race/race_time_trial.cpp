#include <new>
#include "gt3/edition_manifest.h"
#include "core/race/race_mode_helpers.h"
#include "core/race/race_mode_layout.h"
#include "core/race/race_mode_registry.h"
#include "core/race/race_mode_setup.h"
#include "core/race/race_mode_slots.h"
#include "core/race/race_result_slots.h"
#include "race_allocation.h"
#include "race_modes.h"
#include "race_result.h"
#include "core/menu/operator_base.h"
#include "core/system/unit_arena_64.h"
#include "core/hud/race_display_types.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/retry_pause.h"
#include "core/race/replay_pause.h"
#include "core/race/result_bars.h"
#include "core/hud/examination_displayer_types.h"
#include "core/system/rtti_runtime.h"

extern void destroyTrialDisplay(void *display, int flags);
extern void race_basic_set_display(void *race, void *display);
extern void initializeSolitaire(void *race, int mode);
extern void updateRecordOverlay(void *overlay, void *org);
extern const VirtualSlot TrialResultDispatch[] __asm__("_vt$15ResultTimeTrial");
extern const VirtualSlot TimeTrialModeDispatch[];

extern "C" {
void race_basic_set_display_layout__FPv(void *, const char *);
void constructRacePauseWithRetryRaw(void *) __asm__("__18RacePauseWithRetry");
void destroyRacePauseWithRetryRaw(void *, int) __asm__("_$_18RacePauseWithRetry");
void constructTrialDisplayRaw(void *) __asm__("__12TrialDisplay");
void constructDynamicsConductorTimeTrialRaw(void *) __asm__("__26DynamicsConductorTimeTrial");
void *raceSolitaireTypeInfo() __asm__("__tf13RaceSolitaire");
extern int raceSolitaireTypeInfoObj[3] __asm__("__ti13RaceSolitaire");
}

enum {
    solitaireSize = GT3_SOLITAIRE_MODE_SIZE
};

struct TimeTrialRaceLayout : SolitaireDispatch {
    ModeOrganization *organization;
    unsigned char pad08[solitaireSize - 8];
    int trialIndex;
};

inline RetryModePause::RetryModePause() { constructRacePauseWithRetryRaw(this); }
inline RetryModePause::~RetryModePause() { destroyRacePauseWithRetryRaw(this, 0); }
inline TrialResults::TrialResults() { dispatch = reinterpret_cast<const int *>(TrialResultDispatch); }
inline TrialModeDisplay::TrialModeDisplay() { constructTrialDisplayRaw(this); }
inline TrialModeDisplay::~TrialModeDisplay() { destroyTrialDisplay(this, 0); }
inline TrialDynamics::TrialDynamics() { constructDynamicsConductorTimeTrialRaw(this); }

DEFINE_RACE_ALLOCATION(RaceTimeTrial)

const char *RaceTimeTrial::className() {
    return "RaceTimeTrial";
}

RaceTimeTrial *RaceTimeTrial::create() {
    return new RaceTimeTrial(0);
}

RaceTimeTrial *RaceTimeTrial::construct(void *memory) {
    return ::new (memory) RaceTimeTrial(0);
}

RaceTimeTrial::RaceTimeTrial(int mode)
    : grid((dispatch = reinterpret_cast<const unsigned int *>(TimeTrialModeDispatch), flags = mode, dispatch)) {
    race_basic_set_display_layout__FPv(this, "RACE_MODE_TIME_TRIAL");
    race_basic_set_display(this, &display);
    display.setInput(reinterpret_cast<SolitaireGhost *>(reinterpret_cast<unsigned char *>(this) + sizeof(RaceBasic)));
    conductor = &dynamics;
}

void destroyTimeTrialMode(void *race, int flags) {
    unsigned char *p = (unsigned char *)race;
    reinterpret_cast<ModeDispatchHeader *>(p)->dispatch = TimeTrialModeDispatch;
    destroyTrialDisplay(p + (sizeof(RaceSolitaire) + 0xea14), 2);
    reinterpret_cast<ReplayPause *>(p + (sizeof(RaceSolitaire) + 0xe4d4))->ReplayPause::~ReplayPause();
    reinterpret_cast<RacePauseWithRetry *>(p + (sizeof(RaceSolitaire) + 0xe204))->RacePauseWithRetry::~RacePauseWithRetry();
    unsigned char *resource = p + (sizeof(RaceSolitaire) + 0xe1e0);
    reinterpret_cast<ResultBaseDispatchHeader *>(resource)->dispatch = RaceResultBaseDispatch;
    destroySolitaireMode(p, 0);
    if (flags & 1)
        RaceTimeTrial::operator delete(p, sizeof(RaceTimeTrial));
}

void setupTimeTrial(void *race, int mode) {
    unsigned char *p = (unsigned char *)race;
    unsigned char *result = p + (solitaireSize + 0xe1e0);
    ((ResultTimeTrial *)result)->setTrialIndex(reinterpret_cast<TimeTrialRaceLayout *>(p)->trialIndex);
    initializeSolitaire(p, mode);
    if (mode != 1) {
        race_basic_set_pause_obj(p, p + (solitaireSize + 0xe204));
        race_basic_set_result_obj(p, result);
    } else {
        useReplayPause(p, p + (solitaireSize + 0xe4d4), reinterpret_cast<SolitaireSession *>(p)->organization);
    }
}

void updateTimeTrialRecordView(void *race) {
    SolitaireRace *p = static_cast<SolitaireRace *>(race);
    updateRecordOverlay(p->recordOverlay, p->org);
}

REGISTER_RACE_MODE(RaceTimeTrial)

__asm__(".comm __ti13RaceTimeTrial,12,8");

extern "C" {
extern int raceTimeTrialTypeInfoObj[3] __asm__("__ti13RaceTimeTrial");
}

struct RaceTimeTrialRtti {
    static void *typeInfo() __asm__("__tf13RaceTimeTrial");
};

extern const VirtualSlot TimeTrialModeDispatch[] = {
    { 0, 0, reinterpret_cast<void (*)()>(RaceTimeTrialRtti::typeInfo) },
    VIRTUAL_SLOT(destroyTimeTrialMode__FPvi),
    VIRTUAL_SLOT(update__8RaceBase),
    VIRTUAL_SLOT(drawRacePs2BaseFrame__FPvi),
    VIRTUAL_SLOT(prepareRacePs2BaseCourseFrame__FPv),
    VIRTUAL_SLOT(solitaireMenuMemory),
    VIRTUAL_SLOT(raceBaseDefaultQuery),
    VIRTUAL_SLOT(cameras__8RaceBase),
    VIRTUAL_SLOT(fillReplayHeader__12RecordedRaceP12ReplayHeader),
    VIRTUAL_SLOT(setupTimeTrial__FPvi),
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
    VIRTUAL_SLOT(className__13RaceTimeTrial),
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
    VIRTUAL_SLOT(updateTimeTrialRecordView__FPv),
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

inline void *RaceTimeTrialRtti::typeInfo() {
    if (!raceTimeTrialTypeInfoObj[0]) {
        raceSolitaireTypeInfo();
        __rtti_si(raceTimeTrialTypeInfoObj, "13RaceTimeTrial", raceSolitaireTypeInfoObj);
    }
    return raceTimeTrialTypeInfoObj;
}
