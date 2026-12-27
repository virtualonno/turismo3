#include <new>
#include "core/hud/examination_display_common.h"
#include "core/race/race_event_queue.h"
#include "core/race/race_mode_layout.h"
#include "core/race/race_mode_registry.h"
#include "core/race/race_mode_slots.h"
#include "core/system/virtual_slot.h"
#include "core/system/rtti_runtime.h"
#include "race_allocation.h"
#include "race_modes.h"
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
#include "core/hud/examination_displayer_types.h"

extern void constructRaceBGM(MessageHeader *object);
extern void destroyLicenseDisplay(void *, int);
extern void race_basic_set_display(void *, void *);
extern void initializeSolitaire(void *race, int mode);
extern void race_basic_set_pause_obj(void *race, unsigned char *screen);

extern "C" {
void constructRacePauseWithRetryRaw(void *) __asm__("__18RacePauseWithRetry");
void destroyRacePauseWithRetryRaw(void *, int) __asm__("_$_18RacePauseWithRetry");
void constructLicenseDisplayRaw(void *) __asm__("__14LicenseDisplay");
void constructDynamicsConductorLicenseRaw(void *) __asm__("__24DynamicsConductorLicense");
void destroyReplayPauseRaw(void *, int) __asm__("_$_11ReplayPause");
void attachReplayPauseRaw(void *, void *) __asm__("attach__11ReplayPauseP16RaceOrganization");
void deleteLicenseModeRaw(void *, int) __asm__("__dl__11RaceLicensePvUi");
void destroyRacePlaybackEntry(void *, int) __asm__("_$_10RaceBGMPS2");
void freeRaceHeapMemoryRaw(void *, int) __asm__("freeRaceHeapMemory__FPv");
void race_basic_set_display_layout__FPv(void *, const char *);
void *raceSolitaireTypeInfo() __asm__("__tf13RaceSolitaire");
void *raceBgmPs2TypeInfo() __asm__("__tf10RaceBGMPS2");
void *racePauseWithRetryTypeInfo() __asm__("__tf18RacePauseWithRetry");
extern int raceSolitaireTypeInfoObj[3] __asm__("__ti13RaceSolitaire");
extern int raceBgmPs2TypeInfoObj[3] __asm__("__ti10RaceBGMPS2");
extern int racePauseWithRetryTypeInfoObj[3] __asm__("__ti18RacePauseWithRetry");

void slot___tf14RaceLicenseBGM() __asm__("__tf14RaceLicenseBGM");
void slot_destroyRaceLicenseBgm() __asm__("destroy__14RaceLicenseBgmi");
void slot_updateCues__12RacePlayback() __asm__("updateCues__12RacePlayback");
void slot_raceStatsFloatAt__FUiUi() __asm__("raceStatsFloatAt__FUiUi");
void slot_raceStatsWordAt__FUiUi() __asm__("raceStatsWordAt__FUiUi");
void slot_raceLicenseBgmOnEvent() __asm__("onEvent__14RaceLicenseBgmii");
void slot_pause__9RaceMusic() __asm__("pause__9RaceMusic");
void slot_resume__9RaceMusic() __asm__("resume__9RaceMusic");
void slot_stopRaceMusicIfNeeded__FPv() __asm__("stopRaceMusicIfNeeded__FPv");
}

struct RaceLicenseBgm {
    int pad0;
    virtual ~RaceLicenseBgm();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7Slot();
    virtual void v7();
    void destroy(int flags);
    void onEvent(int ev, int arg);
};

extern "C" void startRacePlaybackGroup(RaceLicenseBgm *, int, int) __asm__("startGroup__12RacePlaybackii");

struct RaceLicenseNameView {
};

struct RaceLicenseState {
    const void *vptr;
    unsigned char pad4[licensePauseOffset - 4];
    unsigned char pause0[0x21ad0 - 0x21800];
    unsigned char pause1[0x22010 - 0x21ad0];
    unsigned char bgm[0x229c8 - 0x22010];
    unsigned char disp[4];
    void destroy(int flags);
};

struct RaceLicensePauseView {
    void *vptr;
    void *ctx;
    unsigned char pad8[licensePauseOffset - 8];
    unsigned char pause0[0x21ad0 - 0x21800];
    unsigned char pause1[4];
    void setupPause(int mode);
};

struct RaceLicenseEventView {
    void *vptr;
    char *ctx;
};

struct LicensePauseView {
    void destroy(int flags);
};

struct RaceLicenseDeferred {
    static void destroyPause(LicensePauseView *self, int flags) __asm__("destroy__16LicensePauseViewi");
    static void *pauseTypeInfo() __asm__("__tf12LicensePause");
    static void *bgmTypeInfo() __asm__("__tf14RaceLicenseBGM");
    static void *modeTypeInfo() __asm__("__tf11RaceLicense");
};

extern const VirtualSlot LicenseModeDispatch[];
extern const VirtualSlot LicenseBGMDispatch[];
extern const VirtualSlot LicensePauseDispatch[];

MessageHeader *constructLicenseBGM(MessageHeader *object);

inline LicenseModePause::LicenseModePause(const unsigned int *) {
    constructRacePauseWithRetryRaw(this);
    dispatch = reinterpret_cast<const int *>(LicensePauseDispatch);
}
inline LicenseModePause::~LicenseModePause() { destroyRacePauseWithRetryRaw(this, 0); }
inline LicenseModeMusic::LicenseModeMusic() {
    constructLicenseBGM(reinterpret_cast<MessageHeader *>(this));
}
inline LicenseModeMusic::~LicenseModeMusic() {
    reinterpret_cast<RaceLicenseBgm *>(this)->destroy(0);
}
inline LicenseModeDisplay::LicenseModeDisplay() { constructLicenseDisplayRaw(this); }
inline LicenseModeDisplay::~LicenseModeDisplay() { destroyLicenseDisplay(this, 0); }
inline LicenseDynamics::LicenseDynamics() { constructDynamicsConductorLicenseRaw(this); }

__asm__(".comm __ti11RaceLicense,12,8");

extern int raceLicenseTypeInfoObj[3] __asm__("__ti11RaceLicense");
__asm__(".comm __ti14RaceLicenseBGM,12,8");

extern int raceLicenseBgmTypeInfoObj[3] __asm__("__ti14RaceLicenseBGM");
__asm__(".comm __ti12LicensePause,12,8");

extern int licensePauseTypeInfoObj[3] __asm__("__ti12LicensePause");

MessageHeader *constructLicenseBGM(MessageHeader *object) {
    constructRaceBGM(object);
    object->dispatch = LicenseBGMDispatch;
    return object;
}

void RaceLicenseBgm::destroy(int flags) {
    *reinterpret_cast<const VirtualSlot **>(reinterpret_cast<char *>(this) + 4) = LicenseBGMDispatch;
    destroyRacePlaybackEntry(this, 0);
    if (flags & 1) {
        freeRaceHeapMemoryRaw(this, 2488);
    }
}

void RaceLicenseBgm::onEvent(int ev, int arg) {
    if (ev == 20) {
        this->v7();
    } else {
        startRacePlaybackGroup(this, ev, arg);
    }
}

DEFINE_RACE_ALLOCATION(RaceLicense)

const char *raceLicenseClassName(RaceLicenseNameView *) {
    return "RaceLicense";
}

RaceLicense *RaceLicense::create() {
    return new RaceLicense();
}

RaceLicense *RaceLicense::construct(void *memory) {
    return ::new (memory) RaceLicense();
}

RaceLicense::RaceLicense() : pause(dispatch = reinterpret_cast<const unsigned int *>(LicenseModeDispatch)) {
    race_basic_set_display_layout__FPv(this, "RACE_MODE_LICENSE");
    race_basic_set_display(this, &display);
    display.setInput(reinterpret_cast<SolitaireGhost *>(reinterpret_cast<unsigned char *>(this) + sizeof(RaceBasic)));
    conductor = &dynamics;
    music = &bgm;
}

void RaceLicenseState::destroy(int flags) {
    this->vptr = LicenseModeDispatch;
    destroyLicenseDisplay(this->disp, 2);
    reinterpret_cast<RaceLicenseBgm *>(this->bgm)->destroy(2);
    destroyReplayPauseRaw(this->pause1, 2);
    destroyRacePauseWithRetryRaw(this->pause0, 2);
    destroySolitaireMode(this, 0);
    if (flags & 1) {
        deleteLicenseModeRaw(this, licenseModeSize);
    }
}

void RaceLicensePauseView::setupPause(int mode) {
    initializeSolitaire(this, mode);
    if (mode != 1) {
        race_basic_set_pause_obj(this, this->pause0);
    } else {
        attachReplayPauseRaw(this->pause1, this->ctx);
        race_basic_set_pause_obj(this, this->pause1);
    }
}

void postRaceLicenseFinishEvent(RaceLicenseEventView *obj) {
    reinterpret_cast<RaceEventQueue *>(obj->ctx + 132)->post(3, 0, 0);
}

extern "C" void licensePauseNoop(void) {
}

REGISTER_RACE_MODE(RaceLicense)

extern const VirtualSlot LicenseModeDispatch[] = {
    { 0, 0, reinterpret_cast<void (*)()>(RaceLicenseDeferred::modeTypeInfo) },
    VIRTUAL_SLOT(destroyRaceLicense),
    VIRTUAL_SLOT(update__8RaceBase),
    VIRTUAL_SLOT(drawRacePs2BaseFrame__FPvi),
    VIRTUAL_SLOT(prepareRacePs2BaseCourseFrame__FPv),
    VIRTUAL_SLOT(solitaireMenuMemory),
    VIRTUAL_SLOT(raceBaseDefaultQuery),
    VIRTUAL_SLOT(cameras__8RaceBase),
    VIRTUAL_SLOT(fillReplayHeader__12RecordedRaceP12ReplayHeader),
    VIRTUAL_SLOT(setupRaceLicensePause),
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
    VIRTUAL_SLOT(raceLicenseClassName),
    VIRTUAL_SLOT(solitaireSlotPtr__FPv),
    VIRTUAL_SLOT(solitaireSlotById__FPvi),
    VIRTUAL_SLOT(pollRaceScene__FPc),
    VIRTUAL_SLOT(update__12SolitaireRunf),
    VIRTUAL_SLOT(updateRacePs2BaseFrame__FPv),
    VIRTUAL_SLOT(race_basic_handle_pause__FPv),
    VIRTUAL_SLOT(racePs2BaseUpdateNoop),
    VIRTUAL_SLOT(postRaceLicenseFinishEvent),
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

extern const VirtualSlot LicenseBGMDispatch[] = {
    { 0, 0, reinterpret_cast<void (*)()>(RaceLicenseDeferred::bgmTypeInfo) },
    VIRTUAL_SLOT(destroyRaceLicenseBgm),
    VIRTUAL_SLOT(updateCues__12RacePlayback),
    VIRTUAL_SLOT(raceStatsFloatAt__FUiUi),
    VIRTUAL_SLOT(raceStatsWordAt__FUiUi),
    VIRTUAL_SLOT(raceLicenseBgmOnEvent),
    VIRTUAL_SLOT(pause__9RaceMusic),
    VIRTUAL_SLOT(resume__9RaceMusic),
    VIRTUAL_SLOT(stopRaceMusicIfNeeded__FPv),
};

extern const VirtualSlot LicensePauseDispatch[] = {
    { 0, 0, reinterpret_cast<void (*)()>(RaceLicenseDeferred::pauseTypeInfo) },
    { 0, 0, reinterpret_cast<void (*)()>(RaceLicenseDeferred::destroyPause) },
    VIRTUAL_SLOT(reset__18RacePauseWithRetry),
    VIRTUAL_SLOT(update__18RacePauseWithRetryP7ControlP16RaceOrganization),
    VIRTUAL_SLOT(draw__18RacePauseWithRetryP7Surface),
};

static inline const char *raceLicenseTypeName() { return "11RaceLicense"; }
static inline const char *raceLicenseBgmTypeName() { return "14RaceLicenseBGM"; }
static inline const char *licensePauseTypeName() { return "12LicensePause"; }

inline void RaceLicenseDeferred::destroyPause(LicensePauseView *self, int flags) {
    destroyRacePauseWithRetryRaw(self, flags);
}

inline void *RaceLicenseDeferred::pauseTypeInfo() {
    if (!licensePauseTypeInfoObj[0]) {
        racePauseWithRetryTypeInfo();
        __rtti_si(licensePauseTypeInfoObj, licensePauseTypeName(), racePauseWithRetryTypeInfoObj);
    }
    return licensePauseTypeInfoObj;
}

inline void *RaceLicenseDeferred::bgmTypeInfo() {
    if (!raceLicenseBgmTypeInfoObj[0]) {
        raceBgmPs2TypeInfo();
        __rtti_si(raceLicenseBgmTypeInfoObj, raceLicenseBgmTypeName(), raceBgmPs2TypeInfoObj);
    }
    return raceLicenseBgmTypeInfoObj;
}

inline void *RaceLicenseDeferred::modeTypeInfo() {
    if (!raceLicenseTypeInfoObj[0]) {
        raceSolitaireTypeInfo();
        __rtti_si(raceLicenseTypeInfoObj, raceLicenseTypeName(), raceSolitaireTypeInfoObj);
    }
    return raceLicenseTypeInfoObj;
}
