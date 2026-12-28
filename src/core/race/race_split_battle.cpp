#ifdef __GNUG__
#pragma implementation "split_battle_info.h"
#endif
#include <new>
#include "gt3/compiler.h"
#include "core/camera/shot_bank.h"
#include "core/graphics/surface.h"
#include "core/menu/operator_base.h"
#define GT3_EMIT_RACE_DISPLAY_BASE_RTTI
#include "core/hud/split_display.h"
#include "core/hud/race_display_types.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/race_pause.h"
#include "core/race/replay_pause.h"
#include "core/race/result_bars.h"
#define GT3_EMIT_RACE_SPLIT_BATTLE_RTTI
#include "core/race/split_battle_info.h"
#include "core/race/battle_mode_common.h"
#include "core/race/player_equipment_view.h"
#include "core/race/race_entry.h"
#include "core/race/race_event_ids.h"
#include "core/race/race_info_players.h"
#include "core/race/race_information_slots.h"
#include "core/race/race_mode_helpers.h"
#include "core/race/race_mode_layout.h"
#include "core/race/race_mode_registry.h"
#include "core/race/race_mode_setup.h"
#include "core/race/race_mode_slots.h"
#include "core/system/control.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "game/RaceEntryPS2.h"
#include "race_allocation.h"
#include "race_modes.h"
#include "race_organization.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"

struct DisplayHeader;
struct GhostEntry;
struct SplitOrganization;
struct TwoPlayerInfo;

extern const VirtualSlot SplitBattleModeDispatch[];
extern const VirtualSlot SplitBattleBaseDispatch[];
extern const VirtualSlot splitBattleInfoDispatch[];
extern const VirtualSlot TwoPlayerDispatch[];
extern const int SplitResultDispatch[];
extern int raceStartupFlags[];

extern void race_basic_dtor(void *racePtr, int flags);
extern void race_basic_init(void *object, int playback);
extern void race_basic_update(void *object, float seconds);
extern void race_basic_handle_pause(void *object);
extern void race_basic_set_display(void *race, void *display);
extern void requestRacePs2BaseStop(void *object);
extern void processBasicRaceCourse(RaceBasic *, void *);
extern void updateRecordOverlay(void *overlay, void *org);
extern void setResultArcadeIcons(unsigned int result, unsigned int icons);
extern void setGhostLock(GhostEntry *entry, int locked);
extern void *saveSolitaireReplayBuffer(void *buffer, void *source, int all);
extern void loadSolitaireReplayBuffer(void *buffer, const void *dest, int);
extern int resetSolitaireReplayBuffer(void *buffer, int);
extern void race_split_display_advance(void *object);
extern void race_split_display_set_current_car(void *object, int value);
extern void race_split_display_set_preview_car(void *object, int value);
extern void race_split_display_set_view(void *object, int value);

extern "C" {
void *constructTwoPlayerInfoRaw(void *) __asm__("__13TwoPlayerInfo");
void race_basic_set_display_layout__FPv(void *, const char *);
void constructDynamicsConductorBattle2P(void *) __asm__("__25DynamicsConductorBattle2P");
void constructRaceInputHeaderRaw(void *) __asm__("__15RaceInputHeader");
void destroyRaceInputHeaderRaw(void *, int) __asm__("_$_15RaceInputHeader");
void constructRaceSplitDisplayRaw(void *) __asm__("__16RaceSplitDisplay");
void destroyRaceSplitDisplayRaw(void *, int) __asm__("_$_16RaceSplitDisplay");
void destroyRacePauseRaw(void *, int) __asm__("_$_9RacePause");
void destroyReplayPauseRaw(void *, int) __asm__("_$_11ReplayPause");
void attachGhostSlot(void *, unsigned);
void *getDefaultRaceInput(void *, int);
void post__14RaceEventQueueiii(void *, int, int, int);
void setHudDrawMode(int mask);
void pglClearColor(unsigned int color);
int drawSplitDisplayActive(...) __asm__("race_split_display_draw_active__FPvi");
int copyCarEquipmentState(...) __asm__("copyEquipment__FP17CarEquipmentStatePC17CarEquipmentState");
}

void destroyTwoPlayerInfo(RaceInfoHeader *info, int flags);
void destroySplitBattleBase(DisplayHeader *object, int flags);
void handleSplitBattlePauseExtra(void *race);

struct SplitBattleInfoLayout {
    unsigned char base[72];
    int playerCount;
    unsigned char middle[8];
    const VirtualSlot *vtable;
    SplitBattleInfoLayout() __asm__("__26RaceSplitBattleInformation");
};

struct SplitBasicRaw {
    const unsigned int *dispatch;
    void *organization;
    void *conductor;
    void *music;
    unsigned char modeData[0xc8c0 - 16];
    SplitBasicRaw() __asm__("__9RaceBasic");
};

struct SplitBattleBaseCtor : SplitBasicRaw {
    SplitBattleBaseCtor() __asm__("__t11RaceBattleT1i2");
};

struct SplitBase : SplitBattleBaseCtor {
    ~SplitBase() { destroySplitBattleBase(reinterpret_cast<DisplayHeader *>(this), 0); }
};

struct SplitDynamics {
    unsigned char data[0x1ac6c - 0xc8c0];
    SplitDynamics(const unsigned int *) { constructDynamicsConductorBattle2P(this); }
};

struct SplitInput {
    unsigned char data[328];
    SplitInput() { constructRaceInputHeaderRaw(this); }
    ~SplitInput() { destroyRaceInputHeaderRaw(this, 0); }
};

struct SplitControl {
    unsigned char state[192];
    virtual ~SplitControl();
};

struct SplitPlayerInput : SplitControl {
    struct Recording {
        int state;
        int mode;
        unsigned char data[88];
        void attach(int index) {
            mode = 0;
            attachGhostSlot(this, index);
        }
    } recording;
    int settings[8];
    int secondPlayer;
    void attach(int index) { recording.attach(index); }
    SplitPlayerInput() __asm__("__15RaceInputHeader");
    virtual ~SplitPlayerInput();
};

struct SplitResults : ArcadeResults {
    SplitResults() { dispatch = SplitResultDispatch; }
};

struct SplitReplayPause {
    unsigned char data[0x540];
    SplitReplayPause() { __11ReplayPausePv(this, reinterpret_cast<void *>(1)); }
    ~SplitReplayPause() { _$_11ReplayPause(this, 0); }
};

struct SplitModeDisplay {
    unsigned char data[sizeof(RaceSplitBattle) - 0x2a358];
    SplitModeDisplay() { constructRaceSplitDisplayRaw(this); }
    ~SplitModeDisplay() { destroyRaceSplitDisplayRaw(this, 0); }
};

struct SplitConstruction : SplitBase {
    SplitDynamics dynamics;
    SplitInput replayInput;
    SplitPlayerInput players[2];
    CarIconBuffer icons[7];
    SplitResults results;
    ModePause pause;
    SplitReplayPause replay;
    SplitModeDisplay display;
    SplitConstruction() __asm__("__15RaceSplitBattle");
};

struct BattleInput {
    unsigned char input[328];
};

struct SplitBattleLayout {
    const unsigned int *dispatch;
    unsigned char baseAndDynamics[0x1ac6c - 0x00004];
    unsigned char localInput[0x1adb4 - 0x1ac6c];
    BattleInput inputs[2];
    unsigned char carIcons[0x29220 - 0x1b044];
    BattleResults results;
    unsigned char resultsTail[0x29b6c - 0x29b40];
    unsigned char pause[0x29e18 - 0x29b6c];
    unsigned char replayPause[0x2a358 - 0x29e18];
    unsigned char display[4];
};

struct SplitBattleSetupLayout : SolitaireDispatch {
    ModeOrganization *organization;
    unsigned char cameraState[10176 - 8];
    struct {
        GhostEntry *entry;
        unsigned char channelState[9408 - 4];
    } channels[2];
};

struct ShotBankCurrentLayout {
    unsigned char channelsState[0x96d8];
    int current;
};

struct SplitBattleRaceLayout {
    unsigned char baseState[0x1adb4];
    unsigned char entrySlots[2][328];
};

struct SplitRace : BattleReplayHost {
    unsigned char *organization;
    unsigned char state[0x9784 - 8];
    int mode;

    int requestedPause(int id) {
        return *reinterpret_cast<int *>(player(id) + 244);
    }
};

struct SplitDisplayEvents {
    void updateStart() __asm__("updateStart__17DisplayRaceEvents");
    void drain() __asm__("drain__17DisplayRaceEvents");
};

struct SplitCamera {
    virtual ~SplitCamera();
    virtual void v02(); virtual void v03(); virtual void v04(); virtual void v05();
    virtual void v06(); virtual void v07(); virtual void v08(); virtual void v09();
    virtual void v10(); virtual void v11(); virtual void v12(); virtual void v13();
    virtual int displayMode();
};

struct SplitSceneDispatch {
    virtual ~SplitSceneDispatch();
    virtual void v02(); virtual void v03(); virtual void v04(); virtual void v05();
    virtual void v06();
    virtual ShotBank *camera();
};

struct SplitScene : SplitSceneDispatch {
    SplitDisplayEvents *events;
    unsigned char state[0x2a358 - 8];
    SplitDisplay display;
    virtual ~SplitScene();
};

struct SplitOptions {
    unsigned char data[80];
    int keepSplitView; // Splits the screen in the other modes too.
};

struct SplitGameStatus {
    unsigned char data[0x2ff38];
    SplitOptions split;
    SplitOptions *splitOptions() { return &split; }
};

namespace gt2k_game {
SplitGameStatus *getGameStatus();
}

struct SplitBattleResults {
    int state, timer;
    virtual ~SplitBattleResults();
    virtual void initialize(void *organization, int playback);
    virtual void reset();
    virtual void advance(void *organization, Control *control);
    virtual void draw(Surface *target, SplitOrganization *race);
};

struct SplitPause {
    int state, timer;
    virtual ~SplitPause();
    virtual void reset();
    virtual int update(Control *control, void *organization);
    virtual void draw(Surface *target, SplitOrganization *race, ShotView *view);
};

struct SplitBattleDispatch {
    virtual ~SplitBattleDispatch();
    virtual void v02(); virtual void v03(); virtual void v04(); virtual void v05();
    virtual void v06(); virtual void v07(); virtual void v08(); virtual void v09();
    virtual void v10(); virtual void v11(); virtual void v12(); virtual void v13();
    virtual void v14(); virtual void v15(); virtual void v16(); virtual void v17();
    virtual void v18(); virtual void v19(); virtual void v20(); virtual void v21();
    virtual void v22(); virtual void v23(); virtual void v24(); virtual void v25();
    virtual void v26(); virtual void v27(); virtual void v28(); virtual void v29();
    virtual void v30(); virtual void v31(); virtual void v32(); virtual void v33();
    virtual void v34(); virtual void v35(); virtual void v36(); virtual void v37();
    virtual void v38(); virtual void v39(); virtual void v40(); virtual void v41();
    virtual void v42(); virtual void v43(); virtual void v44();
    virtual void drawScene(Surface *target);
    virtual void drawDisplay(Surface *target);
    virtual void drawMessages(Surface *target);
    virtual void drawViewport(Surface *target, int flags, float aspect);
};

struct SplitBattle : SplitBattleDispatch {
    SplitOrganization *organization;
    unsigned char basic[64 - 8];
    ShotBank shots;
    unsigned char scene[0x9784 - 64 - sizeof(ShotBank)];
    int mode;
    unsigned char modeState[0x9790 - 0x9788];
    int paused;
    unsigned char passes[0xc6f4 - 0x9794];
    ViewBounds mirror;
    unsigned char bases[0xc880 - 0xc6f4 - sizeof(ViewBounds)];
    SplitPause *pause;
    SplitBattleResults *results;
    unsigned char state[0x2a358 - 0xc888];
    SplitDisplay display;

    void setMirror(int x, int y, int width, int height, float depth) {
        const float verticalScale = VIDEO_VERTICAL_SCALE;
        ViewBounds *view = &mirror;
        view->left = x - width / 2;
        view->top = (y - height / 2) * verticalScale;
        view->width = width;
        view->height = height * verticalScale;
        view->depth = depth;
    }
    ShotBank *camera() { return &shots; }
    virtual ~SplitBattle();
    void draw(Surface *target);
};

struct TwoPlayerInfo : InfoLifetime {
    const unsigned int *dispatch;
    PlayerRecord players[2];
    int indices[2];
    int count;

    TwoPlayerInfo();
};

SplitBattleInfoLayout::SplitBattleInfoLayout() {
    constructTwoPlayerInfoRaw(this);
    playerCount = 2;
    vtable = splitBattleInfoDispatch;
}

void race_battle2_info_dtor(void *infoPtr, int flags) {
    unsigned char *p = (unsigned char *)infoPtr;
    *reinterpret_cast<const VirtualSlot **>(p + 84) = splitBattleInfoDispatch;
    destroyTwoPlayerInfo(reinterpret_cast<RaceInfoHeader *>(p), flags);
}

RaceEntryBase *createSplitBattleEntries() {
    return new RaceEntryPS2();
}

void applySplitBattleEquipment(void *info, void *car) {
    unsigned char *c = reinterpret_cast<unsigned char *>(car);
    int idx = *reinterpret_cast<int *>(c + 0x14);
    unsigned char *src = reinterpret_cast<unsigned char *>(info) + 0x58 + (idx << 9);
    CarEquipmentState *dst = reinterpret_cast<CarEquipmentState *>(c + 0x20);
    copyEquipment(dst, reinterpret_cast<const CarEquipmentState *>(src + 0x18));
    reinterpret_cast<EquipmentSlot *>(dst)->id = idx + 256;
    if (reinterpret_cast<EquipmentSlot *>(dst)->enabled != 0) {
        *reinterpret_cast<int *>(c + 0x20e8) = *reinterpret_cast<int *>(src + 0x10);
        *reinterpret_cast<int *>(c + 0x20e4) = *reinterpret_cast<int *>(src + 0x0c);
    }
}

void initializeSplitBattleGrid(const void *, RaceOrganization *organization)
    __asm__("initializeGrid__C26RaceSplitBattleInformationP16RaceOrganization");
void initializeSplitBattleGrid(const void *, RaceOrganization *organization) {
    organization->resetGrid();
}

DEFINE_RACE_ALLOCATION(RaceSplitBattle)

const char *RaceSplitBattle::className() {
    return "RaceSplitBattle";
}

RaceSplitBattle *RaceSplitBattle::create() {
    return new RaceSplitBattle();
}

RaceSplitBattle *RaceSplitBattle::construct(void *memory) {
    return ::new (memory) RaceSplitBattle();
}

SplitConstruction::SplitConstruction() : dynamics(dispatch = reinterpret_cast<const unsigned int *>(SplitBattleModeDispatch)) {
    race_basic_set_display_layout__FPv(this, "RACE_MODE_2P_BATTLE");
    race_basic_set_display(this, &display);
    conductor = &dynamics;
    for (int i = 0; i < 2; ++i) {
        reinterpret_cast<Control *>(&players[i])->open(20 + i);
        players[i].attach(i);
        players[i].secondPlayer = i != 0;
    }
}

void destroySplitBattleMode(void *race, int flags) {
    SplitBattleLayout *p = static_cast<SplitBattleLayout *>(race);
    p->dispatch = reinterpret_cast<const unsigned int *>(SplitBattleModeDispatch);
    reinterpret_cast<Control *>(&p->inputs[0])->close();
    reinterpret_cast<Control *>(&p->inputs[1])->close();
    destroyRaceSplitDisplayRaw(p->display, 2);
    destroyReplayPauseRaw(p->replayPause, 2);
    destroyRacePauseRaw(p->pause, 2);
    p->results.close();
    if (p->inputs) {
        BattleInput *end = &p->inputs[2];
        while (p->inputs != end)
            reinterpret_cast<BattleControl *>(--end)->release(0);
    }
    destroyRaceInputHeaderRaw(p->localInput, 2);
    destroySplitBattleBase(reinterpret_cast<DisplayHeader *>(race), 0);
    if (flags & 1)
        RaceSplitBattle::operator delete(race, sizeof(RaceSplitBattle));
}

void setupSplitBattle(void *race, int mode) {
    unsigned char *p = (unsigned char *)race;
    race_basic_init(p, mode);
    if (mode != 1) {
        race_basic_set_pause_obj(p, p + 0x29b6c);
        race_basic_set_result_obj(p, p + 0x29220);
    } else {
        useReplayPause(p, p + 0x29e18, reinterpret_cast<SolitaireSession *>(p)->organization);
    }
    ((ShotBank *)(p + 64))->setPrevious(2);
    for (int i = 0; i < 2; ++i) {
        GhostEntry *entry = (GhostEntry *)(p + 0x1adb4 + i * 328);
        setGhostLock(entry, mode);
        reinterpret_cast<SplitBattleSetupLayout *>(p)->channels[i].entry = entry;
        ShotBank *bank = (ShotBank *)(p + 64);
        unsigned char *shots = (unsigned char *)bank;
        bank->setCurrent(i);
        int current = reinterpret_cast<ShotBankCurrentLayout *>(shots)->current;
        initializeShotView(shots + current * 9408 + 1184, i, 0);
    }
}

void updateSplitBattleOverlay(void *race) {
    unsigned char *r = reinterpret_cast<unsigned char *>(race);
    void *overlay = r + 0x1b044;
    updateRecordOverlay(overlay, *reinterpret_cast<void **>(r + 4));
    setResultArcadeIcons(reinterpret_cast<unsigned int>(r + 0x29220), reinterpret_cast<unsigned int>(overlay));
}

ee_u64 splitBattleModeSlotPtr(unsigned int race) {
    return reinterpret_cast<int>(reinterpret_cast<SplitBattleRaceLayout *>(race)->entrySlots[0]);
}

void *splitBattleEntrySlot(void *race, int id) {
    unsigned int idx = static_cast<unsigned int>(id - 256);
    if (idx < 2) {
        return static_cast<SplitBattleRaceLayout *>(race)->entrySlots[idx];
    }
    return getDefaultRaceInput(race, id);
}

void updateSplitBattle(SplitRace *race, float dt) {
    race_basic_update(race, dt);
    handleSplitBattlePauseExtra(race);
    switch (race->mode) {
    case 0:
        if (race->requestedPause(256))
            post__14RaceEventQueueiii(race->organization + 132, racePlayerPauseEvent, 0, 2);
        if (race->requestedPause(257))
            post__14RaceEventQueueiii(race->organization + 132, racePlayerPauseEvent, 1, 2);
        break;
    case 1:
        if (race->requestedPause(256) || race->requestedPause(257))
            post__14RaceEventQueueiii(race->organization + 132, 1, 0, 0);
        break;
    case 2:
        break;
    }
}

void handleSplitBattlePause(void *race) {
    race_basic_handle_pause(race);
    handleSplitBattlePauseExtra(race);
}

void handleSplitBattlePauseExtra(void *race) {
    SplitScene *scene = static_cast<SplitScene *>(race);
    scene->events->updateStart();
    for (int i = 0; i < 2; ++i) {
        ShotBank *shots = scene->camera();
        shots->setCurrent(i);
        SplitDisplay *display = &scene->display;
        display->select(i);
        race_split_display_set_current_car(display, i);
        ShotChannel *channel = &shots->channels[shots->current];
        race_split_display_set_preview_car(display, channel->selection.first);
        SplitCamera *view = reinterpret_cast<SplitCamera *>(shots->channels[i].view);
        race_split_display_set_view(display, view->displayMode());
    }
    race_split_display_advance(&scene->display);
    scene->events->drain();
}

void initSplitBattleBase(void *race) {
    requestRacePs2BaseStop(race);
    static_cast<RaceStateFlags *>(race)->splitFlag = 1;
}

void SplitBattle::draw(Surface *target) {
    SplitOrganization *race = organization;
    if (mode == 0 || gt2k_game::getGameStatus()->splitOptions()->keepSplitView) {
        int width = target->width;
        int height = target->getDisplayHeight();
        if (!raceStartupFlags[0]) {
            // One view above the other.
            height >>= 1;
            Surface view;
            view = *target;
            camera()->setCurrent(0);
            display.select(0);
            view.setViewport(0, 0, width, height);
            setMirror(320, 36, 240, 40, 2.0f);
            drawViewport(&view, 1, 1.2f);
            drawDisplay(&view);
            camera()->setCurrent(1);
            display.select(1);
            view.setViewport(0, height, width, height);
            setMirror(320, 28, 240, 40, 2.0f);
            drawViewport(&view, 1, 1.2f);
            drawDisplay(&view);
        } else {
            // Side by side, with the scenes letterboxed.
            int top = height / 6;
            int sceneHeight = height * 8 / 11;
            width >>= 1;
            target->bindDraw();
            pglClearColor(0);
            setHudDrawMode(1);
            Surface view;
            view = *target;
            setMirror(160, 28, 140, 46, 1.3f);
            camera()->setCurrent(0);
            display.select(0);
            view.setViewport(0, top, width, sceneHeight);
            drawViewport(&view, 1, 1.0f);
            view.setViewport(0, 0, width, height);
            drawDisplay(&view);
            camera()->setCurrent(1);
            display.select(1);
            view.setViewport(width, top, width, sceneHeight);
            drawViewport(&view, 1, 1.0f);
            view.setViewport(width, 0, width, height);
            drawDisplay(&view);
        }
    } else {
        camera()->setCurrent(0);
        display.select(0);
        drawScene(target);
        drawDisplay(target);
    }
    if (results)
        results->draw(target, race);
    if (paused)
        pause->draw(target, race, camera()->channels[0].view);
    drawMessages(target);
}

void drawSplitBattleActiveDisplay(unsigned int race, ee_u64 surface, ee_u64 flags) {
    drawSplitDisplayActive(
        reinterpret_cast<unsigned int>(&reinterpret_cast<SplitScene *>(race)->display),
        surface, flags);
}

void processSplitBattleCourse(RaceSplitBattle *race, void *context) {
    processBasicRaceCourse(race, context);
}

void *saveBattleReplay(BattleReplayHost *race, BattleReplayFile *file) {
    void *payload = file->payload;
    void *next = saveSolitaireReplayBuffer(race->player(256) + 196, payload, 1);
    return saveSolitaireReplayBuffer(race->player(257) + 196, next, 1);
}

void loadBattleReplay(BattleReplayHost *race, BattleReplayFile *file) {
    file->players = 2;
    loadSolitaireReplayBuffer(race->player(256) + 196, file, 1);
    loadSolitaireReplayBuffer(race->player(257) + 196, file, 1);
}

int resetBattleReplay(BattleReplayHost *race) {
    int first = resetSolitaireReplayBuffer(race->player(256) + 196, 1);
    return first + resetSolitaireReplayBuffer(race->player(257) + 196, 1);
}

TwoPlayerInfo::TwoPlayerInfo() : dispatch(reinterpret_cast<const unsigned int *>(TwoPlayerDispatch)) {
    for (int i = 0; i < 2; ++i)
        players[i].clear();
    count = 0;
}

void destroyTwoPlayerInfo(RaceInfoHeader *info, int flags) {
    info->dispatch = reinterpret_cast<const unsigned int *>(TwoPlayerDispatch);
    PlayerRecord *first = reinterpret_cast<TwoPlayerInfo *>(info)->players;
    if (first) {
        PlayerRecord *end = first + 2;
        while (first != end)
            (--end)->~PlayerRecord();
    }
    destroyRaceInformation(info, flags);
}

SplitBattleBaseCtor::SplitBattleBaseCtor() {
    dispatch = reinterpret_cast<const unsigned int *>(SplitBattleBaseDispatch);
}

void destroySplitBattleBase(DisplayHeader *object, int flags) {
    reinterpret_cast<ModeDispatchHeader *>(object)->dispatch = SplitBattleBaseDispatch;
    race_basic_dtor(object, 0);
    if (flags & 1) RaceBasic::operator delete(object, sizeof(RaceBasic));
}

RaceModeRegistration RaceSplitBattleRegistration = { 0, 0 };
RaceModeDescriptor RaceSplitBattleDescriptor = {
    "RaceSplitBattle", sizeof(RaceSplitBattle),
    reinterpret_cast<void *(*)()>(&RaceSplitBattle::create),
    reinterpret_cast<void *(*)(void *, unsigned int)>(&RaceSplitBattle::construct)
};

void registerRaceSplitBattle() {
    RaceSplitBattleRegistration.link(&RaceSplitBattleDescriptor);
}

extern const VirtualSlot SplitBattleModeDispatch[] = {
    VIRTUAL_SLOT(__tf15RaceSplitBattle),
    VIRTUAL_SLOT(destroySplitBattleMode__FPvi),
    VIRTUAL_SLOT(update__8RaceBase),
    VIRTUAL_SLOT(draw__11SplitBattleP7Surface),
    VIRTUAL_SLOT(prepareRacePs2BaseCourseFrame__FPv),
    VIRTUAL_SLOT(menuMemory__8RaceBase),
    VIRTUAL_SLOT(raceBaseDefaultQuery),
    VIRTUAL_SLOT(cameras__8RaceBase),
    VIRTUAL_SLOT(fillReplayHeader__12RecordedRaceP12ReplayHeader),
    VIRTUAL_SLOT(setupSplitBattle__FPvi),
    VIRTUAL_SLOT(prepareGhosts__8RaceBase),
    VIRTUAL_SLOT(replaySize__8RaceBase),
    VIRTUAL_SLOT(saveRaceBaseReplay__FPvT0),
    VIRTUAL_SLOT(fillRaceReplaySummary),
    VIRTUAL_SLOT(saveBattleReplay__FP16BattleReplayHostP16BattleReplayFile),
    VIRTUAL_SLOT(loadBattleReplay__FP16BattleReplayHostP16BattleReplayFile),
    VIRTUAL_SLOT(resetBattleReplay__FP16BattleReplayHost),
    VIRTUAL_SLOT(ghostSize__8RaceBase),
    VIRTUAL_SLOT(saveRaceBaseGhostReplay__FPvT0),
    VIRTUAL_SLOT(fillTrialReplaySummary),
    VIRTUAL_SLOT(loadGhostCar__8RaceBasePv),
    VIRTUAL_SLOT(loadGhostInput__8RaceBasePv),
    VIRTUAL_SLOT(saveGhostInput__8RaceBasePv),
    VIRTUAL_SLOT(raceBaseQuery22__FPC8RaceBase),
    VIRTUAL_SLOT(keepRecord__8RaceBase),
    VIRTUAL_SLOT(className__15RaceSplitBattle),
    VIRTUAL_SLOT(splitBattleModeSlotPtr__FUi),
    VIRTUAL_SLOT(splitBattleEntrySlot__FPvi),
    VIRTUAL_SLOT(pollRaceScene__FPc),
    VIRTUAL_SLOT(updateSplitBattle__FP9SplitRacef),
    VIRTUAL_SLOT(updateRacePs2BaseFrame__FPv),
    VIRTUAL_SLOT(handleSplitBattlePause__FPv),
    VIRTUAL_SLOT(racePs2BaseUpdateNoop),
    VIRTUAL_SLOT(postRaceFinishEvents__FPv),
    VIRTUAL_SLOT(initSplitBattleBase__FPv),
    VIRTUAL_SLOT(stop__8RaceBasei),
    VIRTUAL_SLOT(race_basic_finalize__FPv),
    VIRTUAL_SLOT(startRacePs2BaseSound__FPv),
    VIRTUAL_SLOT(pauseRacePs2BaseSound__FPv),
    VIRTUAL_SLOT(waitRaceFrame__FPv),
    VIRTUAL_SLOT(fitTires__8RaceBase),
    VIRTUAL_SLOT(racePlayerEntryLeafFlag__FUi),
    VIRTUAL_SLOT(runRace),
    VIRTUAL_SLOT(restartRacePs2BaseIfRequested__FPv),
    VIRTUAL_SLOT(updateSplitBattleOverlay__FPv),
    VIRTUAL_SLOT(drawScene__12RaceViewportP7Surface),
    VIRTUAL_SLOT(drawSplitBattleActiveDisplay__FUiUlUl),
    VIRTUAL_SLOT(processSplitBattleCourse__FP15RaceSplitBattlePv),
    VIRTUAL_SLOT(drawViewport__12RaceViewportP7Surfaceif),
    VIRTUAL_SLOT(drawRaceScene__FP13RaceSceneView),
    VIRTUAL_SLOT(drawShadows__15RaceScenePassesP7Surfacei),
    VIRTUAL_SLOT(drawCars__15RaceScenePassesP7Surfaceiif),
    VIRTUAL_SLOT(drawReflections__15RaceScenePassesP7Surface),
    VIRTUAL_SLOT(drawCarMeters__15RaceScenePasses),
    VIRTUAL_SLOT(drawMirror__10RaceMirrorP7Surfacei),
    CAR_FRAME_AND_FLARES_SLOTS,
};

extern const VirtualSlot SplitBattleBaseDispatch[] = {
    VIRTUAL_SLOT(__tft11RaceBattleT1i2),
    VIRTUAL_SLOT(destroySplitBattleBase__FP13DisplayHeaderi),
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
extern const VirtualSlot splitBattleInfoDispatch[] = {
    VIRTUAL_SLOT(__tf26RaceSplitBattleInformation),
    VIRTUAL_SLOT(race_battle2_info_dtor__FPvi),
    VIRTUAL_SLOT(getEventId__C15RaceInformation),
    VIRTUAL_SLOT(raceInformationResolvedId__FPv),
    VIRTUAL_SLOT(setRaceInformationOverrideId__FPvUl),
    VIRTUAL_SLOT(createSplitBattleEntries__Fv),
    VIRTUAL_SLOT(informationLastQuery),
    VIRTUAL_SLOT(secondOverride__C15RaceInformation),
    VIRTUAL_SLOT(raceInfoSetWord48__FUiUi),
    VIRTUAL_SLOT(getEntryLimit__C15RaceInformation),
    VIRTUAL_SLOT(raceInformationQuery9__FPC15RaceInformation),
    VIRTUAL_SLOT(applySplitBattleEquipment__FPvT0),
    VIRTUAL_SLOT(initializeGrid__C26RaceSplitBattleInformationP16RaceOrganization),
    VIRTUAL_SLOT(choosePresets__14PresetSelectorP10PresetRacePii),
    VIRTUAL_SLOT(chooseRange__14PresetSelectorP10PresetRaceii),
    VIRTUAL_SLOT(identityRaceInformation),
};
}

extern const VirtualSlot TwoPlayerDispatch[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tft22RaceBattleInformationT1i2),
    VIRTUAL_SLOT(destroyTwoPlayerInfo__FP14RaceInfoHeaderi),
    VIRTUAL_SLOT(getEventId__C15RaceInformation),
    VIRTUAL_SLOT(raceInformationResolvedId__FPv),
    VIRTUAL_SLOT(setRaceInformationOverrideId__FPvUl),
    VIRTUAL_SLOT(raceInformationQuery4__FPC15RaceInformation),
    VIRTUAL_SLOT(informationLastQuery),
    VIRTUAL_SLOT(secondOverride__C15RaceInformation),
    VIRTUAL_SLOT(raceInfoSetWord48__FUiUi),
    VIRTUAL_SLOT(getEntryLimit__C15RaceInformation),
    VIRTUAL_SLOT(raceInformationQuery9__FPC15RaceInformation),
    VIRTUAL_SLOT(raceInformationReservedSlot),
    VIRTUAL_SLOT(initializeGrid__C15RaceInformationP16RaceOrganization),
    VIRTUAL_SLOT(choosePresets__14PresetSelectorP10PresetRacePii),
    VIRTUAL_SLOT(chooseRange__14PresetSelectorP10PresetRaceii),
    VIRTUAL_SLOT(identityRaceInformation),
};
