#include <new>
#include "gt3/edition_manifest.h"
#include "core/race/race_info_header.h"
#include "core/race/race_information_slots.h"
#include "core/race/race_mode_layout.h"
#include "core/race/race_mode_registry.h"
#include "core/race/race_mode_slots.h"
#include "race_allocation.h"
#include "race_modes.h"
#include "race_result.h"
#include "core/menu/operator_base.h"
#include "core/system/rtti_runtime.h"
#include "core/system/unit_arena_64.h"
#include "core/hud/race_display_types.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/race_pause.h"
#include "core/race/replay_pause.h"
#include "core/race/result_bars.h"

extern void race_single_player_dtor(void *racePtr, int flags);
extern void race_single_player_init(void *object, int playback);
extern void race_basic_set_pause_obj(void *object, unsigned char *screen);
extern void race_basic_set_result_obj(void *object, unsigned char *screen);
extern void updateRecordOverlay(void *overlay, void *org);
extern void setResultArcadeIcons(unsigned int result, unsigned int icons);

extern "C" {
void constructSinglePlayerInfo(void *) __asm__("__16SinglePlayerInfo");
void destroySinglePlayerInfoRef(void *, int) __asm__("destroySinglePlayerInfo__FP14RaceInfoHeaderi");
void race_basic_set_display_layout__FPv(void *, const char *);
void *raceSinglePlayerTypeInfo() __asm__("__tf16RaceSinglePlayer");
void *raceSinglePlayerInfoTypeInfo() __asm__("__tf27RaceSinglePlayerInformation");
extern int raceSinglePlayerTypeInfoObj[3] __asm__("__ti16RaceSinglePlayer");
extern int raceSinglePlayerInfoTypeInfoObj[3] __asm__("__ti27RaceSinglePlayerInformation");
void slot_race_arcade_info_dtor__FPvi() __asm__("race_arcade_info_dtor__FPvi");
void slot_race_arcade_single_dtor__FPvi() __asm__("race_arcade_single_dtor__FPvi");
void slot_className__16RaceArcadeSingle() __asm__("className__16RaceArcadeSingle");
}

extern const int raceResultBaseDispatchRef[] __asm__("_vt$14RaceResultBase");
extern const VirtualSlot ArcadeInfoDispatch[];
extern const VirtualSlot ArcadeModeDispatch[];
extern const VirtualSlot ArcadeSingleModeDispatch[];

static const int singleOverlayOffset = GT3_SINGLE_OVERLAY_OFFSET;

static inline void attachArcadeOverlay(unsigned char *display, void *overlay) {
    *reinterpret_cast<void **>(display + 28) = overlay;
}

void *race_arcade_info_ctor(void *infoPtr) {
    RaceInfoHeader *info = reinterpret_cast<RaceInfoHeader *>(infoPtr);
    constructSinglePlayerInfo(info);
    info->dispatch = reinterpret_cast<const unsigned int *>(ArcadeInfoDispatch);
    return info;
}

void race_arcade_info_dtor(void *infoPtr, int flags) {
    RaceInfoHeader *info = reinterpret_cast<RaceInfoHeader *>(infoPtr);
    info->dispatch = reinterpret_cast<const unsigned int *>(ArcadeInfoDispatch);
    destroySinglePlayerInfoRef(info, flags);
}

DEFINE_RACE_ALLOCATION(RaceArcade)

const char *RaceArcade::className() {
    return "RaceArcade";
}

RaceArcade *RaceArcade::create() {
    return new RaceArcade();
}

RaceArcade *RaceArcade::construct(void *memory) {
    return ::new (memory) RaceArcade();
}

RaceArcade::RaceArcade() : grid(dispatch = reinterpret_cast<const unsigned int *>(ArcadeModeDispatch)) {
    race_basic_set_display_layout__FPv(this, "RACE_MODE_SINGLE");
    conductor = &dynamics;
}

void race_arcade_dtor(void *racePtr, int flags) {
    unsigned char *r = (unsigned char *)racePtr;
    reinterpret_cast<ModeDispatchHeader *>(r)->dispatch = ArcadeModeDispatch;
    reinterpret_cast<ReplayPause *>(r + arcadeReplayOffset)->ReplayPause::~ReplayPause();
    reinterpret_cast<RacePause *>(r + arcadePauseOffset)->RacePause::~RacePause();
    unsigned char *res = r + arcadeResultOffset;
    reinterpret_cast<ResultWindow *>(res + 12)->ResultWindow::~ResultWindow();
    reinterpret_cast<ResultBaseDispatchHeader *>(res)->dispatch = raceResultBaseDispatchRef;
    race_single_player_dtor(r, 0);
    if (flags & 1)
        RaceArcade::operator delete(r, arcadeModeSize);
}

void race_arcade_init(void *racePtr, int mode) {
    unsigned char *r = (unsigned char *)racePtr;
    race_single_player_init(r, mode);
    if (mode != 1) {
        race_basic_set_pause_obj(r, r + arcadePauseOffset);
        race_basic_set_result_obj(r, r + arcadeResultOffset);
    } else {
        unsigned char *p2 = r + arcadeReplayOffset;
        reinterpret_cast<ReplayPause *>(p2)->attach(*reinterpret_cast<RaceOrganization **>(r + 4));
        race_basic_set_pause_obj(r, p2);
        race_basic_set_result_obj(r, 0);
    }
}

void updateArcadeOverlay(void *race) {
    unsigned char *r = reinterpret_cast<unsigned char *>(race);
    void *overlay = r + singleOverlayOffset;
    updateRecordOverlay(overlay, *reinterpret_cast<void **>(r + 4));
    setResultArcadeIcons(reinterpret_cast<unsigned int>(r + (singleOverlayOffset + 0xe1dc)), reinterpret_cast<unsigned int>(overlay));
    attachArcadeOverlay(r + 0xc8c0, overlay);
}

DEFINE_RACE_ALLOCATION(RaceArcadeSingle)

const char *RaceArcadeSingle::className() {
    return "RaceArcadeSingle";
}

RaceArcadeSingle *RaceArcadeSingle::create() {
    return new RaceArcadeSingle();
}

void *constructArcadeSingleIfNonNull(void *ptr) {
    return ::new (ptr) RaceArcadeSingle();
}

RaceArcadeSingle::RaceArcadeSingle() {
    *reinterpret_cast<const VirtualSlot **>(this) = ArcadeSingleModeDispatch;
}

void race_arcade_single_dtor(void *racePtr, int flags) {
    unsigned char *r = (unsigned char *)racePtr;
    *(const VirtualSlot **)r = ArcadeSingleModeDispatch;
    race_arcade_dtor(r, 0);
    if (flags & 1)
        RaceArcadeSingle::operator delete(r, arcadeModeSize);
}

// Both modes add nothing to the layout of the arcade mode.
RaceModeDescriptor RaceArcadeDescriptor = {
    "RaceArcade", arcadeModeSize,
    reinterpret_cast<void *(*)()>(&RaceArcade::create),
    reinterpret_cast<void *(*)(void *, unsigned int)>(&RaceArcade::construct)
};
RaceModeStartup RaceArcadeRegistration(&RaceArcadeDescriptor);
RaceModeDescriptor RaceArcadeSingleDescriptor = {
    "RaceArcadeSingle", arcadeModeSize,
    reinterpret_cast<void *(*)()>(&RaceArcadeSingle::create),
    reinterpret_cast<void *(*)(void *, unsigned int)>(&constructArcadeSingleIfNonNull)
};
RaceModeStartup RaceArcadeSingleRegistration(&RaceArcadeSingleDescriptor);

__asm__(".comm __ti10RaceArcade,12,8\n"
        ".comm __ti21RaceArcadeInformation,12,8\n"
        ".comm __ti16RaceArcadeSingle,12,8");

extern "C" {
extern int raceArcadeSingleTypeInfoObj[3] __asm__("__ti16RaceArcadeSingle");
extern int raceArcadeTypeInfoObj[3] __asm__("__ti10RaceArcade");
extern int raceArcadeInfoTypeInfoObj[3] __asm__("__ti21RaceArcadeInformation");
void *raceArcadeTypeInfoRef() __asm__("__tf10RaceArcade");
}

struct RaceArcadeRtti {
    static void *infoTypeInfo() __asm__("__tf21RaceArcadeInformation");
    static void *modeTypeInfo() __asm__("__tf10RaceArcade");
    static void *singleTypeInfo() __asm__("__tf16RaceArcadeSingle");
};

extern const VirtualSlot ArcadeSingleModeDispatch[] = {
    { 0, 0, reinterpret_cast<void (*)()>(RaceArcadeRtti::singleTypeInfo) },
    VIRTUAL_SLOT(race_arcade_single_dtor__FPvi),
    VIRTUAL_SLOT(update__8RaceBase),
    VIRTUAL_SLOT(drawRacePs2BaseFrame__FPvi),
    VIRTUAL_SLOT(prepareRacePs2BaseCourseFrame__FPv),
    VIRTUAL_SLOT(menuMemory__8RaceBase),
    VIRTUAL_SLOT(raceBaseDefaultQuery),
    VIRTUAL_SLOT(cameras__8RaceBase),
    VIRTUAL_SLOT(fillReplayHeader__12RecordedRaceP12ReplayHeader),
    VIRTUAL_SLOT(race_arcade_init__FPvi),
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
    VIRTUAL_SLOT(className__16RaceArcadeSingle),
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
    VIRTUAL_SLOT(updateArcadeOverlay__FPv),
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

extern const VirtualSlot ArcadeModeDispatch[] = {
    { 0, 0, reinterpret_cast<void (*)()>(RaceArcadeRtti::modeTypeInfo) },
    VIRTUAL_SLOT(race_arcade_dtor__FPvi),
    VIRTUAL_SLOT(update__8RaceBase),
    VIRTUAL_SLOT(drawRacePs2BaseFrame__FPvi),
    VIRTUAL_SLOT(prepareRacePs2BaseCourseFrame__FPv),
    VIRTUAL_SLOT(menuMemory__8RaceBase),
    VIRTUAL_SLOT(raceBaseDefaultQuery),
    VIRTUAL_SLOT(cameras__8RaceBase),
    VIRTUAL_SLOT(fillReplayHeader__12RecordedRaceP12ReplayHeader),
    VIRTUAL_SLOT(race_arcade_init__FPvi),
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
    VIRTUAL_SLOT(className__10RaceArcade),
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
    VIRTUAL_SLOT(updateArcadeOverlay__FPv),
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

extern const VirtualSlot ArcadeInfoDispatch[] = {
    { 0, 0, reinterpret_cast<void (*)()>(RaceArcadeRtti::infoTypeInfo) },
    VIRTUAL_SLOT(race_arcade_info_dtor__FPvi),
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

static inline const char *raceArcadeSingleTypeName() { return "16RaceArcadeSingle"; }
static inline const char *raceArcadeTypeName() { return "10RaceArcade"; }
static inline const char *raceArcadeInfoTypeName() { return "21RaceArcadeInformation"; }

inline void *RaceArcadeRtti::infoTypeInfo() {
    if (!raceArcadeInfoTypeInfoObj[0]) {
        raceSinglePlayerInfoTypeInfo();
        __rtti_si(raceArcadeInfoTypeInfoObj, raceArcadeInfoTypeName(), raceSinglePlayerInfoTypeInfoObj);
    }
    return raceArcadeInfoTypeInfoObj;
}

inline void *RaceArcadeRtti::modeTypeInfo() {
    if (!raceArcadeTypeInfoObj[0]) {
        raceSinglePlayerTypeInfo();
        __rtti_si(raceArcadeTypeInfoObj, raceArcadeTypeName(), raceSinglePlayerTypeInfoObj);
    }
    return raceArcadeTypeInfoObj;
}

inline void *RaceArcadeRtti::singleTypeInfo() {
    if (!raceArcadeSingleTypeInfoObj[0]) {
        raceArcadeTypeInfoRef();
        __rtti_si(raceArcadeSingleTypeInfoObj, raceArcadeSingleTypeName(), raceArcadeTypeInfoObj);
    }
    return raceArcadeSingleTypeInfoObj;
}
