#include <new>
#include "gt3/edition_manifest.h"
#include "core/camera/shot_bank.h"
#define GT3_EMIT_RACE_DISPLAY_BASE_RTTI
#include "core/hud/race_display_base.h"
#include "core/race/race_mode_layout.h"
#include "core/race/race_mode_registry.h"
#include "core/race/race_mode_slots.h"
#include "core/race/race_scene_view.h"
#include "core/system/virtual_slot.h"
#include "game/PauseBase.h"
#include "game/RacePS2Base.h"
#include "race_allocation.h"
#include "race_modes.h"
#include "race_organization.h"
#include "core/hud/race_display_types.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"
#include "core/hud/race_message_clear.h"
#include "core/system/rtti_runtime.h"

extern void *initializeRacePS2(void *);
extern void destroyRacePs2Base(void *, int);
extern void closeRaceScene(RaceSceneView *view);
extern void prepareConsoleRace(void *, int) __asm__("prepareScene__11ConsoleRacei");
extern void updateRaceEffects(RaceBase *race, float seconds) __asm__("updateEffects__15FrameControllerf");
extern void constructRaceDisplay(struct BasicDisplayMember *) __asm__("__11RaceDisplay");
extern void destroyRaceDisplay(void *, int) __asm__("_$_11RaceDisplay");

extern "C" {
void beforeRaceBasicDraw(void *, int);
int findRaceLayoutRef(void *) __asm__("findRaceLayout__FPvPCc");
void *racePs2BaseTypeInfo() __asm__("__tf11RacePS2Base");
extern int racePs2BaseTypeInfoObj[3] __asm__("__ti11RacePS2Base");
}

extern unsigned char raceModeDatabaseRef[] __asm__("raceModeDatabase");
extern const VirtualSlot displayedModeDispatch[];
extern const VirtualSlot basicModeDispatch[];

struct BasicPauseScreen {
    int elapsedFrames, timeoutFrames;
    virtual ~BasicPauseScreen();
    virtual void reset();
    virtual int update(Control *control, void *organization);
    virtual void draw(Surface *surface, void *organization, ShotView *view);
};

struct BasicResultScreen {
    int complete, carIndex;
    virtual ~BasicResultScreen();
    virtual void initialize(void *organization, int playback);
    virtual void reset();
    virtual void advance(void *organization, Control *control);
    virtual void draw(Surface *surface, void *organization);
};

struct BasicModeView {
    unsigned char ps2Storage[sizeof(RacePS2Base)];
    BasicPauseScreen *pause;
    BasicResultScreen *result;
    RaceDisplayBase *display;
    int layout;
    unsigned char reservedLayout[0xc8c0 - 0xc890];
    RacePS2Base *ps2() { return reinterpret_cast<RacePS2Base *>(this); }
};

struct RacePS2Lifetime {
    const unsigned int *dispatch;
    unsigned char data[0xc880 - 4];
    RacePS2Lifetime() { initializeRacePS2(this); }
    ~RacePS2Lifetime() { destroyRacePs2Base(this, 0); }
};

struct BasicModeCtor : RacePS2Lifetime {
    void *pause, *result, *display;
    unsigned char reserved[0xc8c0 - 0xc88c];
    BasicModeCtor() __asm__("__9RaceBasic");
};

struct BasicDisplayMember {
    unsigned char data[GT3_DISPLAYED_MODE_SIZE - 0xc8c0];
    BasicDisplayMember(const unsigned int *) {
        constructRaceDisplay(this);
    }
    ~BasicDisplayMember() { destroyRaceDisplay(this, 0); }
};

void race_basic_dtor(void *racePtr, int flags);
void race_basic_set_display(void *race, void *display);
void race_basic_set_display_layout(void *race);
void race_basic_set_paused(void *object, int enable);

extern "C" void *constructRaceBasicRaw(void *) __asm__("__9RaceBasic");

struct BasicLifetime {
    const unsigned int *dispatch;
    unsigned char data[0xc8c0 - 4];
    BasicLifetime() { constructRaceBasicRaw(this); }
    ~BasicLifetime() { race_basic_dtor(this, 0); }
};

struct DisplayedModeCtor : BasicLifetime {
    BasicDisplayMember hud;
    DisplayedModeCtor() __asm__("__24RaceBasicWithRaceDisplay");
};

struct BasicRaceState {
    unsigned char reserved[0xc888];
    struct Listener {
        virtual ~Listener();
        virtual void v2();
        virtual void v3();
        virtual void v4();
        virtual void notify(int event);
    } *listener;
    int status;
    void notify(int event);
    void setStatus(int value);
};

DEFINE_RACE_ALLOCATION(RaceBasic)

const char *RaceBasic::className() {
    return "RaceBasic";
}

RaceBasic *RaceBasic::create() {
    return new RaceBasic();
}

RaceBasic *RaceBasic::construct(void *memory) {
    return ::new (memory) RaceBasic();
}

BasicModeCtor::BasicModeCtor() {
    dispatch = reinterpret_cast<const unsigned int *>(basicModeDispatch);
    display = 0;
    pause = 0;
    result = 0;
    reinterpret_cast<void (*)(void *, const char *)>(&race_basic_set_display_layout)(this, "RACE_MODE_SINGLE");
}

void race_basic_dtor(void *racePtr, int flags) {
    *reinterpret_cast<const VirtualSlot **>(racePtr) = basicModeDispatch;
    destroyRacePs2Base(racePtr, 0);
    if (flags & 1)
        RaceBasic::operator delete(racePtr, 0xc8c0);
}

void race_basic_init(void *object, int playback) {
    BasicModeView *race = static_cast<BasicModeView *>(object);
    prepareConsoleRace(race, playback);
    if (race->display) {
        race->display->initialize(reinterpret_cast<RaceBasic *>(race->ps2()->organization), race->layout, playback);
        race->display->setOptionEnabled(playback == 0);
    }
    if (race->pause)
        race->pause->reset();
    if (race->result)
        race->result->initialize(race->ps2()->organization, playback);
}

void race_basic_finalize(void *object) {
    BasicModeView *race = static_cast<BasicModeView *>(object);
    if (race->display)
        race->display->finalize();
    if (race->result)
        race->result->reset();
    closeRaceScene(reinterpret_cast<RaceSceneView *>(race));
}

enum { PAUSE_BUTTON = 0x10 };

void race_basic_update(void *object, float seconds) {
    BasicModeView *race = static_cast<BasicModeView *>(object);
    updateRaceEffects(race->ps2(), seconds);
    if (race->result) {
        void *organization = race->ps2()->organization;
        race->result->advance(organization, race->ps2()->playerControl());
    }
    if ((race->ps2()->playerControl()->pressed() & PAUSE_BUTTON) && race->ps2()->audioMode == 0) {
        if (race->ps2()->mode == 2) {
            static_cast<RaceOrganization *>(race->ps2()->organization)->events()->post(1, 0, 0);
        } else {
            race_basic_set_paused(race, 1);
            race->ps2()->pauseSound();
        }
    }
}

void race_basic_handle_pause(void *object) {
    BasicModeView *race = static_cast<BasicModeView *>(object);
    switch (race->pause->update(race->ps2()->playerControl(), race->ps2()->organization)) {
    case PauseTimedOut:
        race->ps2()->stop(RACE_ENDED_TIMEOUT);
        break;
    case PauseExit:
        race->ps2()->stop(RACE_ENDED_EXIT);
        break;
    case PauseContinue:
        race_basic_set_paused(race, 0);
        race->ps2()->startSound();
        break;
    case PauseRetry:
        race->ps2()->stop(RACE_ENDED_RETRY);
        break;
    }
}

void race_basic_render_overlay(void *object, int target) {
    BasicModeView *race = static_cast<BasicModeView *>(object);
    beforeRaceBasicDraw(race, target);
    Surface *surface = reinterpret_cast<Surface *>(target);
    void *organization = race->ps2()->organization;
    ShotBank *shots = reinterpret_cast<ShotBank *>(race->ps2()->cameras());
    if (race->display)
        race->display->draw(surface);
    if (race->result)
        race->result->draw(surface, organization);
    if (race->ps2()->paused)
        race->pause->draw(surface, organization, shots->channels[0].view);
}

void race_basic_set_paused(void *object, int enable) {
    BasicModeView *race = static_cast<BasicModeView *>(object);
    race->ps2()->paused = race->pause ? enable : 0;
}

void race_basic_set_pause_obj(void *object, unsigned char *screen) {
    BasicModeView *race = static_cast<BasicModeView *>(object);
    if (race->ps2()->audioMode == 0) {
        BasicPauseScreen *pause = reinterpret_cast<BasicPauseScreen *>(screen);
        race->pause = pause;
        if (pause)
            pause->reset();
    }
}

void race_basic_set_result_obj(void *object, unsigned char *screen) {
    BasicModeView *race = static_cast<BasicModeView *>(object);
    if (race->ps2()->audioMode == 0) {
        BasicResultScreen *result = reinterpret_cast<BasicResultScreen *>(screen);
        race->result = result;
        if (result)
            result->initialize(race->ps2()->organization, race->ps2()->mode);
    }
}

void race_basic_set_display(void *race, void *display) {
    static_cast<BasicModeView *>(race)->display = static_cast<RaceDisplayBase *>(display);
}

void race_basic_set_display_layout(void *race) {
    static_cast<BasicModeView *>(race)->layout = findRaceLayoutRef(raceModeDatabaseRef);
}

DisplayedModeCtor::DisplayedModeCtor() : hud(dispatch = reinterpret_cast<const unsigned int *>(displayedModeDispatch)) {
    race_basic_set_display(this, &hud);
}

void race_basic_with_race_display_dtor(void *racePtr, int flags) {
    unsigned char *r = (unsigned char *)racePtr;
    *reinterpret_cast<const VirtualSlot **>(r) = displayedModeDispatch;
    destroyRaceDisplay(r + 0xc8c0, 2);
    race_basic_dtor(r, 0);
    if (flags & 1)
        RaceBasic::operator delete(r, displayedModeSize);
}

RaceModeRegistration RaceBasicRegistration = { 0, 0 };
RaceModeDescriptor RaceBasicDescriptor = {
    "RaceBasic", sizeof(RaceBasic), reinterpret_cast<void *(*)()>(&RaceBasic::create),
    reinterpret_cast<void *(*)(void *, unsigned int)>(&RaceBasic::construct)
};

void race_basic_static_reg(void) {
    RaceBasicRegistration.link(&RaceBasicDescriptor);
}

__asm__(".comm __ti24RaceBasicWithRaceDisplay,12,8\n"
        ".comm __ti9RaceBasic,12,8");

extern const VirtualSlot displayedModeDispatch[] = {
    VIRTUAL_SLOT(__tf24RaceBasicWithRaceDisplay),
    VIRTUAL_SLOT(race_basic_with_race_display_dtor__FPvi),
    VIRTUAL_SLOT(update__8RaceBase),
    VIRTUAL_SLOT(drawRacePs2BaseFrame__FPvi),
    VIRTUAL_SLOT(prepareRacePs2BaseCourseFrame__FPv),
    VIRTUAL_SLOT(menuMemory__8RaceBase),
    VIRTUAL_SLOT(raceBaseDefaultQuery),
    VIRTUAL_SLOT(cameras__8RaceBase),
    VIRTUAL_SLOT(fillReplayHeader__12RecordedRaceP12ReplayHeader),
    VIRTUAL_SLOT(race_basic_init__FPvi),
    VIRTUAL_SLOT(prepareGhosts__8RaceBase),
    VIRTUAL_SLOT(replaySize__8RaceBase),
    VIRTUAL_SLOT(saveRaceBaseReplay__FPvT0),
    VIRTUAL_SLOT(fillRaceReplaySummary),
    VIRTUAL_SLOT(loadReplay__8RaceBasePv),
    VIRTUAL_SLOT(saveReplayInput__8RaceBasePv),
    VIRTUAL_SLOT(replayInputSize__8RaceBase),
    VIRTUAL_SLOT(ghostSize__8RaceBase),
    VIRTUAL_SLOT(saveRaceBaseGhostReplay__FPvT0),
    VIRTUAL_SLOT(fillTrialReplaySummary),
    VIRTUAL_SLOT(loadGhostCar__8RaceBasePv),
    VIRTUAL_SLOT(loadGhostInput__8RaceBasePv),
    VIRTUAL_SLOT(saveGhostInput__8RaceBasePv),
    VIRTUAL_SLOT(raceBaseQuery22__FPC8RaceBase),
    VIRTUAL_SLOT(keepRecord__8RaceBase),
    VIRTUAL_SLOT(className__9RaceBasic),
    VIRTUAL_SLOT(playerControl__8RaceBase),
    VIRTUAL_SLOT(getDefaultRaceInput),
    VIRTUAL_SLOT(pollRaceScene__FPc),
    VIRTUAL_SLOT(race_basic_update__FPvf),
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
    VIRTUAL_SLOT(racePs2BaseNoop),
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

extern const VirtualSlot basicModeDispatch[] = {
    VIRTUAL_SLOT(__tf9RaceBasic),
    VIRTUAL_SLOT(race_basic_dtor__FPvi),
    VIRTUAL_SLOT(update__8RaceBase),
    VIRTUAL_SLOT(drawRacePs2BaseFrame__FPvi),
    VIRTUAL_SLOT(prepareRacePs2BaseCourseFrame__FPv),
    VIRTUAL_SLOT(menuMemory__8RaceBase),
    VIRTUAL_SLOT(raceBaseDefaultQuery),
    VIRTUAL_SLOT(cameras__8RaceBase),
    VIRTUAL_SLOT(fillReplayHeader__12RecordedRaceP12ReplayHeader),
    VIRTUAL_SLOT(race_basic_init__FPvi),
    VIRTUAL_SLOT(prepareGhosts__8RaceBase),
    VIRTUAL_SLOT(replaySize__8RaceBase),
    VIRTUAL_SLOT(saveRaceBaseReplay__FPvT0),
    VIRTUAL_SLOT(fillRaceReplaySummary),
    VIRTUAL_SLOT(loadReplay__8RaceBasePv),
    VIRTUAL_SLOT(saveReplayInput__8RaceBasePv),
    VIRTUAL_SLOT(replayInputSize__8RaceBase),
    VIRTUAL_SLOT(ghostSize__8RaceBase),
    VIRTUAL_SLOT(saveRaceBaseGhostReplay__FPvT0),
    VIRTUAL_SLOT(fillTrialReplaySummary),
    VIRTUAL_SLOT(loadGhostCar__8RaceBasePv),
    VIRTUAL_SLOT(loadGhostInput__8RaceBasePv),
    VIRTUAL_SLOT(saveGhostInput__8RaceBasePv),
    VIRTUAL_SLOT(raceBaseQuery22__FPC8RaceBase),
    VIRTUAL_SLOT(keepRecord__8RaceBase),
    VIRTUAL_SLOT(className__9RaceBasic),
    VIRTUAL_SLOT(playerControl__8RaceBase),
    VIRTUAL_SLOT(getDefaultRaceInput),
    VIRTUAL_SLOT(pollRaceScene__FPc),
    VIRTUAL_SLOT(race_basic_update__FPvf),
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
    VIRTUAL_SLOT(racePs2BaseNoop),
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

extern "C" {
extern int raceBasicWithDisplayTypeInfoObj[3] __asm__("__ti24RaceBasicWithRaceDisplay");
extern int raceBasicTypeInfoObj[3] __asm__("__ti9RaceBasic");

void *raceBasicTypeInfoDef() __asm__("__tf9RaceBasic");

void *raceBasicWithDisplayTypeInfoDef() __asm__("__tf24RaceBasicWithRaceDisplay");
void *raceBasicWithDisplayTypeInfoDef() {
    if (!raceBasicWithDisplayTypeInfoObj[0]) {
        raceBasicTypeInfoDef();
        __rtti_si(raceBasicWithDisplayTypeInfoObj, "24RaceBasicWithRaceDisplay", raceBasicTypeInfoObj);
    }
    return raceBasicWithDisplayTypeInfoObj;
}
}

void BasicRaceState::notify(int event) { listener->notify(event); }

void BasicRaceState::setStatus(int value) { status = value; }

extern "C" void *raceBasicTypeInfoDef() {
    if (!raceBasicTypeInfoObj[0]) {
        racePs2BaseTypeInfo();
        __rtti_si(raceBasicTypeInfoObj, "9RaceBasic", racePs2BaseTypeInfoObj);
    }
    return raceBasicTypeInfoObj;
}
