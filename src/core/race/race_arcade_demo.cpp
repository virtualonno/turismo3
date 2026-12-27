#ifdef __GNUG__
#pragma implementation "race_allocation.h"
#endif
#include <new>
#include "gt3/compiler.h"
#include "core/garage/car_color_database.h"
#include "core/race/race_information_slots.h"
#include "core/race/race_mode_registry.h"
#include "core/race/race_mode_slots.h"
#include "core/system/control.h"
#include "core/system/video_mode.h"
#include "game/PauseBase.h"
#include "game/RaceArcadeDemoInformation.h"
#include "game/RacePS2Base.h"
#include "race_allocation.h"
#include "race_modes.h"
#include "race_organization.h"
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
#include "core/system/rtti_runtime.h"

extern void *race_arcade_info_ctor(void *infoPtr);
extern void race_arcade_info_dtor(void *infoPtr, int flags);
extern void race_arcade_dtor(void *racePtr, int flags);
extern void race_arcade_init(void *racePtr, int mode);
extern void race_single_player_update(void *object, float seconds);
extern int pollRaceScene(char *view);

extern "C" {
void *raceArcadeTypeInfo() __asm__("__tf10RaceArcade");
void *raceArcadeInfoTypeInfo() __asm__("__tf21RaceArcadeInformation");
extern int raceArcadeTypeInfoObj[3] __asm__("__ti10RaceArcade");
extern int raceArcadeInfoTypeInfoObj[3] __asm__("__ti21RaceArcadeInformation");
void slot___tf25RaceArcadeDemoInformation() __asm__("__tf25RaceArcadeDemoInformation");
void slot_race_arcade_demo_info_dtor__FPvi() __asm__("race_arcade_demo_info_dtor__FPvi");
void slot_demoOverride__C25RaceArcadeDemoInformation() __asm__("demoOverride__C25RaceArcadeDemoInformation");
void slot_race_arcade_demo_info_setup_car__FPvPUc() __asm__("race_arcade_demo_info_setup_car__FPvPUc");
void slot_race_arcade_demo_info_configure__FPvPUc() __asm__("race_arcade_demo_info_configure__FPvPUc");
}

extern const VirtualSlot ArcadeDemoModeDispatch[];
extern const VirtualSlot ArcadeDemoInfoDispatch[];

static const int demoTimeout = 30 * VideoFrameRate;
enum { CONFIRM_BUTTONS = 0xc };

struct ArcadeDemoInfoLayout {
    unsigned char pad00[84];
    const VirtualSlot *dispatch;
    unsigned char pad58[600 - 88];
    unsigned long carKey;
    int gridPosition;
};

struct DemoRaceGrid {
    int count;
};

struct DemoRaceOrg {
    unsigned char pad00[24];
    DemoRaceGrid *grid;
};

struct ArcadeDemoRace {
    unsigned char arcade[sizeof(RaceArcade)];
    int timer;
};

struct ArcadeDemoPause {
    unsigned char race[0xc880];
    PauseBase *screen;
};

void *race_arcade_demo_info_ctor(void *infoPtr) {
    ArcadeDemoInfoLayout *info = reinterpret_cast<ArcadeDemoInfoLayout *>(infoPtr);
    race_arcade_info_ctor(info);
    info->dispatch = ArcadeDemoInfoDispatch;
    info->carKey = 0;
    info->gridPosition = 0;
    return info;
}

void race_arcade_demo_info_dtor(void *infoPtr, int flags) {
    ArcadeDemoInfoLayout *info = reinterpret_cast<ArcadeDemoInfoLayout *>(infoPtr);
    info->dispatch = ArcadeDemoInfoDispatch;
    race_arcade_info_dtor(info, flags);
}

int RaceArcadeDemoInformation::demoOverride() const {
    return resolveSecondOverride(0);
}

void race_arcade_demo_info_setup_car(void *infoPtr, unsigned char *entryPtr) {
    ArcadeDemoInfoLayout *info = reinterpret_cast<ArcadeDemoInfoLayout *>(infoPtr);
    unsigned long carKey = info->carKey;
    if (carKey != 0) {
        EntryCarSpec *car = reinterpret_cast<EntryCarSpec *>(entryPtr + 32);
        car->setCarId(carKey);
        car->setColorId(g_carColorDatabase.getColorId(car->carId(), 0));
    }
}

struct ArcadeDemoGridInfo {
    unsigned char pad00[84];
    virtual ~ArcadeDemoGridInfo();
    virtual void v2();  virtual void v3();  virtual void v4();  virtual void v5();  virtual void v6();
    virtual void v7();  virtual void v8();  virtual void v9();  virtual void v10(); virtual void v11();
    virtual void v12(); virtual void v13();
    virtual int chooseRange(void *raceInfo, int hasCar, int count);
};

void race_arcade_demo_info_configure(void *infoPtr, unsigned char *raceInfo) {
    ArcadeDemoInfoLayout *info = reinterpret_cast<ArcadeDemoInfoLayout *>(infoPtr);
    DemoRaceGrid *tbl = reinterpret_cast<DemoRaceOrg *>(raceInfo)->grid;
    reinterpret_cast<ArcadeDemoGridInfo *>(info)->chooseRange(raceInfo, (info->carKey != 0), tbl->count);
    RaceOrganization *organization = reinterpret_cast<RaceOrganization *>(raceInfo);
    organization->resetGrid();
    int pos = info->gridPosition;
    if (pos != 0)
        organization->moveGridSlot(0, pos - 1);
    else
        organization->moveGridSlot(0, tbl->count - 1);
}

DEFINE_RACE_ALLOCATION(RaceArcadeDemo)

const char *RaceArcadeDemo::className() {
    return "RaceArcadeDemo";
}

RaceArcadeDemo *RaceArcadeDemo::create() {
    return new RaceArcadeDemo();
}

RaceArcadeDemo *RaceArcadeDemo::construct(void *memory) {
    return ::new (memory) RaceArcadeDemo();
}

inline ArcadeDemoBase::~ArcadeDemoBase() { race_arcade_dtor(this, 0); }

RaceArcadeDemo::RaceArcadeDemo() : pause(dispatch = reinterpret_cast<const unsigned int *>(ArcadeDemoModeDispatch)) {
    listener->notify(0);
}

void race_arcade_demo_dtor(void *racePtr, int flags) {
    unsigned char *r = (unsigned char *)racePtr;
    *reinterpret_cast<const VirtualSlot **>(r) = ArcadeDemoModeDispatch;
    reinterpret_cast<ReplayPause *>(r + sizeof(RaceArcade) + 0x2b0)->ReplayPause::~ReplayPause();
    reinterpret_cast<RacePause *>(r + sizeof(RaceArcade) + 4)->RacePause::~RacePause();
    race_arcade_dtor(r, 0);
    if (flags & 1)
        RaceArcadeDemo::operator delete(r, sizeof(RaceArcadeDemo));
}

void race_arcade_demo_init(void *object, int playback) {
    race_arcade_init(object, playback);
    static_cast<ArcadeDemoPause *>(object)->screen->setTimeout(30);
    static_cast<ArcadeDemoRace *>(object)->timer = demoTimeout;
}

int race_arcade_demo_tick(void *object) {
    RacePS2Base *race = static_cast<RacePS2Base *>(object);
    if (static_cast<RaceOrganization *>(race->organization)->takeEvent(7))
        race->stop(RACE_ENDED_INPUT);
    return pollRaceScene(static_cast<char *>(object));
}

void race_arcade_demo_update(void *object, float seconds) {
    RacePS2Base *race = static_cast<RacePS2Base *>(object);
    ArcadeDemoRace *demo = static_cast<ArcadeDemoRace *>(object);
    race_single_player_update(object, seconds);
    if (--demo->timer == 0)
        static_cast<RaceOrganization *>(race->organization)->events()->post(1, 0, 0);
    if (race->mode != 0) {
        demo->timer = demoTimeout;
        return;
    }
    if (race->playerControl()->buttons() & ~CONFIRM_BUTTONS)
        demo->timer = demoTimeout;
}

REGISTER_RACE_MODE(RaceArcadeDemo)

__asm__(".comm __ti14RaceArcadeDemo,12,8\n"
        ".comm __ti25RaceArcadeDemoInformation,12,8");

extern const VirtualSlot ArcadeDemoModeDispatch[] = {
    VIRTUAL_SLOT(__tf14RaceArcadeDemo),
    VIRTUAL_SLOT(race_arcade_demo_dtor__FPvi),
    VIRTUAL_SLOT(update__8RaceBase),
    VIRTUAL_SLOT(drawRacePs2BaseFrame__FPvi),
    VIRTUAL_SLOT(prepareRacePs2BaseCourseFrame__FPv),
    VIRTUAL_SLOT(menuMemory__8RaceBase),
    VIRTUAL_SLOT(raceBaseDefaultQuery),
    VIRTUAL_SLOT(cameras__8RaceBase),
    VIRTUAL_SLOT(fillReplayHeader__12RecordedRaceP12ReplayHeader),
    VIRTUAL_SLOT(race_arcade_demo_init__FPvi),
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
    VIRTUAL_SLOT(className__14RaceArcadeDemo),
    VIRTUAL_SLOT(settings__17SinglePlayerState),
    VIRTUAL_SLOT(singlePlayerModeSlotOrInput__FUiUl),
    VIRTUAL_SLOT(race_arcade_demo_tick__FPv),
    VIRTUAL_SLOT(race_arcade_demo_update__FPvf),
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
    VIRTUAL_SLOT(arcadeDemoQuery40__FPC14RaceArcadeDemo),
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

extern const VirtualSlot ArcadeDemoInfoDispatch[] = {
    VIRTUAL_SLOT(__tf25RaceArcadeDemoInformation),
    VIRTUAL_SLOT(race_arcade_demo_info_dtor__FPvi),
    VIRTUAL_SLOT(getEventId__C15RaceInformation),
    VIRTUAL_SLOT(setRaceSelectionSlot__FUi),
    VIRTUAL_SLOT(select__18SinglePlayerCourseUl),
    VIRTUAL_SLOT(createSinglePlayerEntries__Fv),
    VIRTUAL_SLOT(informationLastQuery),
    VIRTUAL_SLOT(demoOverride__C25RaceArcadeDemoInformation),
    VIRTUAL_SLOT(raceInfoSetWord48__FUiUi),
    VIRTUAL_SLOT(getEntryLimit__C15RaceInformation),
    VIRTUAL_SLOT(raceInformationQuery9__FPC15RaceInformation),
    VIRTUAL_SLOT(race_arcade_demo_info_setup_car__FPvPUc),
    VIRTUAL_SLOT(race_arcade_demo_info_configure__FPvPUc),
    VIRTUAL_SLOT(choosePresets__14PresetSelectorP10PresetRacePii),
    VIRTUAL_SLOT(chooseRange__14PresetSelectorP10PresetRaceii),
    VIRTUAL_SLOT(identityRaceInformation),
};

#define RACE_ARCADE_DEMO_OWNER
#include "race_allocation.h"
