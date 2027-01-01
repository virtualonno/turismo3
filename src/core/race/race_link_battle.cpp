#ifdef __GNUG__
#pragma implementation "RaceLinkBattleInput.h"
#pragma implementation "RaceLinkBattleNodeInput.h"
#endif
#define GT3_EMIT_RACE_LINK_BATTLE_RTTI
#include <new>
#include <stddef.h>
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"
#include "core/camera/shot_bank.h"
#include "core/garage/car_color_database.h"
#include "core/graphics/pgl.h"
#include "core/hud/race_messages.h"
#include "core/menu/operator_base.h"
#define GT3_EMIT_RACE_DISPLAY_BASE_RTTI
#include "core/hud/race_display_base.h"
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
#include "core/race/frame_controller.h"
#include "core/system/control.h"
#include "core/race/link_battle_info.h"
#include "core/race/race_entry.h"
#include "core/race/race_event_queue.h"
#include "core/race/race_info_players.h"
#include "core/race/race_information_slots.h"
#include "core/race/race_input.h"
#include "core/race/race_mode_dispatch.h"
#include "core/race/race_mode_layout.h"
#include "core/race/race_mode_registry.h"
#include "core/race/race_mode_slots.h"
#include "core/system/control.h"
#include "core/system/control_registry.h"
#include "core/system/virtual_slot.h"
#include "game/PauseBase.h"
#include "game/RaceEntryPS2.h"
#include "game/RaceLinkBattleInput.h"
#include "game/RaceLinkBattleNodeInput.h"
#include "game/RacePS2Base.h"
#include "race_allocation.h"
#include "core/race/battle_mode_common.h"
#include "race_modes.h"
#include "race_organization.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"

struct DisplayHeader;
struct EightPlayerInfo;
struct FontDisplay;
struct GhostEntry;
struct RaceDatabaseView;

extern FontDisplay hudFontDisplay;
extern int portReadyCount;
extern const int LinkResultDispatch[];
extern const VirtualSlot LinkBattleModeDispatch[];
extern const VirtualSlot LinkBattleBaseDispatch[];
extern const VirtualSlot linkBattleNodeInputDispatch[] __asm__("_vt$23RaceLinkBattleNodeInput");
extern const VirtualSlot linkBattleInputDispatch[] __asm__("_vt$19RaceLinkBattleInput");
extern const VirtualSlot LinkBattleInfoDispatch[] __asm__("_vt$25RaceLinkBattleInformation");
extern const VirtualSlot EightPlayerDispatch[] __asm__("_vt$t22RaceBattleInformationT1i8");

extern void race_basic_dtor(void *, int);
extern void race_basic_init(void *, int);
extern void race_basic_finalize(void *);
extern void race_basic_set_paused(void *, int);
extern void race_basic_set_display(void *, void *);
extern void race_basic_set_pause_obj(void *, unsigned char *);
extern void race_basic_set_result_obj(void *, unsigned char *);
extern void requestRacePs2BaseStop(void *);
extern void processBasicRaceCourse(RaceBasic *, void *);
extern void updateRecordOverlay(void *, void *);
extern void setResultArcadeIcons(unsigned int, unsigned int);
extern int raceCategoryType(RaceDatabaseView *, unsigned long);
extern int getPortStatus();
extern int isPortInPrimaryGroup(unsigned int);
extern void setGhostLock(GhostEntry *, int);
extern int secondaryFrontActive(ShotBank *);
extern void startLinkWorker();
extern void requestPortStop();
extern void requestPortStart();
extern void finalizeLinkNetworkState();
extern int pollRaceScene(char *);
extern unsigned long isPortResyncPending();
extern int connectionState();
extern int linkReady();
extern int resumePortTransfer();
extern int selectDisplayFont(FontDisplay *, const char *);
extern void drawLinkBackdrop(float, float, float, float);

namespace gt2k_menu {
extern int activePortMode;
}

namespace ilink {
int requestPoll();
}

extern "C" {
EightPlayerInfo *constructEightPlayerInfoRaw(void *) __asm__("__15EightPlayerInfo");
void constructRaceInputHeaderRaw(void *) __asm__("__15RaceInputHeader");
void destroyRaceInputHeaderRaw(void *, int) __asm__("_$_15RaceInputHeader");
DisplayHeader *constructRaceDisplay(DisplayHeader *) __asm__("__11RaceDisplay");
void destroyRaceDisplay(DisplayHeader *, int) __asm__("_$_11RaceDisplay");
void race_basic_set_display_layout__FPv(void *, const char *);
void constructDynamicsConductorBattle2P(void *) __asm__("__25DynamicsConductorBattle2P");
void constructDynamicsConductorBattleMP(void *) __asm__("__25DynamicsConductorBattleMP");
void destroyRacePauseRaw(void *, int) __asm__("_$_9RacePause");
void destroyReplayPauseRaw(void *, int) __asm__("_$_11ReplayPause");
void *constructLinkBattleInputRaw(void *) __asm__("__19RaceLinkBattleInput");
void attachGhostSlot(void *, unsigned);
int linkedPortCount();
int localPortIndex();
int isPortHandshakeComplete();
int exchangeLinkedInputs(ControlRegistry *registry);
void post__14RaceEventQueueiii(void *, int, int, int);
int resolveRaceInformationId(...) __asm__("raceInformationResolvedId__FPv");
void displayPackedColor(FontDisplay *, unsigned);
void placeDisplayTextInt(FontDisplay *, int, int);
void displayFormatted(FontDisplay *, const char *, ...);
void displayTextFlags(FontDisplay *, int);
}

extern "C" void destroyEightPlayerInfo(RaceInfoHeader *info, int flags) __asm__("destroyEightPlayerInfo__FP14RaceInfoHeaderi");
void destroyLinkBattleBase(DisplayHeader *object, int flags);
unsigned int appendLinkBattleGridSlot(unsigned int, unsigned int);
Control *linkBattleSessionFlag(unsigned int);
void race_link_battle_handle_pause(void *object, int target);
void drawLinkWarning();

struct LinkRaceSettings {
    int options[7];
    int start, laps;
    int reserved[2];
    int rules[4];
};

struct LinkSettings {
    unsigned char data[60];
    enum Setting { Default } setting;
    unsigned char more[28];
    int assist, enabled;
    unsigned char tail[2184 - 100];
};

struct LinkOptions {
    unsigned char reserved[1536];
    LinkSettings players[8];
};

struct LinkGameStatus {
    unsigned char data[0x307c8];
    union {
        LinkOptions options;
        struct {
            unsigned char pad[1536];
            LinkRaceSettings link;
        } linkView;
    };
    LinkOptions *linkOptions() { return &options; }
};

namespace gt2k_game {
LinkGameStatus *getGameStatus();
}

struct EightPlayerInfo : InfoLifetime {
    const unsigned int *dispatch;
    PlayerRecord players[8];
    int indices[8];
    int count;

    EightPlayerInfo();
};

struct LinkInfoLifetime {
    int fields[10];
    RecordedRaceSettings settings;
    int raceId[2];
    int category;
    int reserved[2];
    const unsigned int *dispatch;
    unsigned char players[sizeof(EightPlayerInfo) - sizeof(RaceInfoHeader)];
    LinkInfoLifetime() { constructEightPlayerInfoRaw(this); }
    ~LinkInfoLifetime() { destroyEightPlayerInfo(reinterpret_cast<RaceInfoHeader *>(this), 0); }
};

struct LinkBattleInfoCtor : LinkInfoLifetime {
    LinkBattleInfoCtor() __asm__("__14LinkBattleInfo");
};

struct LinkGridCar {
    unsigned char data[8416];
    int grid;
};

struct LinkEntries {
    int count, capacity;
    LinkGridCar **cars;
};

struct LinkRace {
    unsigned char header[24];
    LinkEntries *entries;
};

struct LinkCarSpec : EntryCarSpec {
    int port;
};

struct LinkGridEntry {
    unsigned char links[20];
    int index;
    unsigned char carState[8];
    LinkCarSpec car;
    unsigned char state[8420 - 32 - sizeof(LinkCarSpec)];
    int first, second, setting, assist, enabled, third;
};

struct LinkBattleOverrideId {
    unsigned char base[0x1080];
    unsigned long overrideId;
};

struct LinkBattleInfoLayout {
    unsigned char header[0x48];
    int type;
    unsigned char infoState[0x1080 - 0x4c];
    unsigned long categoryKey;
};

struct LinkBasicRaw {
    const unsigned int *dispatch;
    void *organization;
    void *conductor;
    void *music;
    unsigned char modeData[0xc8c0 - 16];
    LinkBasicRaw() __asm__("__9RaceBasic");
};

struct LinkBattleBaseCtor : LinkBasicRaw {
    LinkBattleBaseCtor() __asm__("__t11RaceBattleT1i8");
};

struct LinkBase : LinkBattleBaseCtor {
    ~LinkBase() { destroyLinkBattleBase(reinterpret_cast<DisplayHeader *>(this), 0); }
};

struct LinkBattleInputRaw {
    unsigned char state[0xc0];
    const void *dispatch;
    unsigned char inputState[0x148 - 0xc4];
    LinkNodeRecord *node;
    LinkBattleInputRaw() __asm__("__19RaceLinkBattleInput");
};

struct LinkNodeInputSlot {
    unsigned char state[0xc0];
    const VirtualSlot *dispatch;
    unsigned char replay[sizeof(GhostRecordSlot)];
    int input[9];
    union {
        LinkSettings *node;
        LinkNodeRecord *record;
    };
    LinkNodeInputSlot() {
        constructRaceInputHeaderRaw(this);
        dispatch = linkBattleNodeInputDispatch;
    }
    ~LinkNodeInputSlot() {
        reinterpret_cast<RaceLinkBattleNodeInput *>(this)->destroySlot(0);
    }
};

struct LinkDynamics {
    unsigned char data[0x1ac6c - 0xc8c0];
    LinkDynamics(const unsigned int *) {
        // US/EU link battles use the multiplayer conductor; JP reuses the 2P battle conductor.
#if GT3_MULTIPLAYER_CONDUCTOR
        constructDynamicsConductorBattleMP(this);
#else
        constructDynamicsConductorBattle2P(this);
#endif
    }
};

struct LinkLocalInput {
    unsigned char control[328];
    LinkSettings *settings;
    LinkLocalInput() { constructLinkBattleInputRaw(this); }
    ~LinkLocalInput() { reinterpret_cast<RaceLinkBattleInput *>(this)->RaceLinkBattleInput::destroySlot(0); }
};

struct LinkResults : ArcadeResults {
    int node, status;
    LinkResults() { dispatch = LinkResultDispatch; }
};

struct LinkModeDisplay {
    unsigned char data[GT3_LINK_MODE_DISPLAY_END - 0x2ab38];
    LinkModeDisplay() { constructRaceDisplay(reinterpret_cast<DisplayHeader *>(this)); }
    ~LinkModeDisplay() { destroyRaceDisplay(reinterpret_cast<DisplayHeader *>(this), 0); }
};

struct LinkBattleState {
    unsigned char reserved[0x1b818];
    int status;
    void setStatus(int value);
};

struct LinkConstruction : LinkBase {
    LinkDynamics dynamics;
    LinkLocalInput local;
    LinkNodeInputSlot nodes[8];
    Control *selected;
    CarIconBuffer icons[7];
    LinkResults results;
    ModePause pause;
    ModeReplayPause replay;
    LinkModeDisplay display;
    int portMode, portIndex;
    int driverIndex, column, columns, row, rows;
    unsigned viewFlags;
    LinkConstruction() __asm__("__14RaceLinkBattle");
    void setView(int x, int width, int y, int height) {
        column = x;
        columns = width;
        row = y;
        rows = height;
    }
    void configurePorts();
};

struct LinkNodeControl {
    unsigned char input[332];
};

struct LinkBattleLayout {
    const unsigned int *dispatch;
    unsigned char baseAndDynamics[0x1ac6c - 0x00004];
    unsigned char localInput[0x1adb8 - 0x1ac6c];
    LinkNodeControl nodes[8];
    unsigned char selectedAndIcons[0x299f8 - 0x1b818];
    BattleResults results;
    unsigned char resultsTail[0x2a34c - 0x2a318];
    unsigned char pause[0x2a5f8 - 0x2a34c];
    unsigned char replayPause[0x2ab38 - 0x2a5f8];
    unsigned char display[4];
};

struct LinkReplayPause {
    unsigned char data[0x540];
    void attach(RaceOrganization *) __asm__("attach__11ReplayPauseP16RaceOrganization");
};

struct LinkRaceDriver {
    int links[5];
    int index;
};

struct LinkRaceOrder {
    int entries[5];
    LinkRaceDriver *leader;
};

struct LinkDisplayEvents {
    int header[6];
    LinkRaceOrder *entries;
    unsigned char state[132 - 28];
    unsigned char queue[0x820];
    void updateStart() __asm__("updateStart__17DisplayRaceEvents");
    void drain() __asm__("drain__17DisplayRaceEvents");
};

struct LinkRaceResults {
    int state, port;
    virtual ~LinkRaceResults();
    virtual void initialize(void *organization, int playback);
    virtual void reset();
    virtual void advance(LinkDisplayEvents *organization, Control *control);
};

struct LinkSessionDisplay {
    unsigned char data[GT3_RACE_DISPLAY_LINK_DATA_SIZE], replay, tail[GT3_RACE_DISPLAY_LINK_TAIL_SIZE];
    void enableReplay() { replay = 1; }
};

struct LinkRaceSession : RaceModeControllerView {
    LinkDisplayEvents *race;
    unsigned char basic[0xc884 - 8];
    LinkRaceResults *result;
    RaceDisplayBase *display;
    unsigned char modeState[0x299f8 - 0xc88c];
    struct Results {
        int state, port;
        unsigned char data[0xa34c - 0x99f8 - 8];
        void setPort(int value) { port = value; }
    } results;
    unsigned char pause[0x2ac];
    LinkReplayPause replay;
    LinkSessionDisplay hud;
    int mode, localPort, driver;
    ViewLayout layout;
    int state, pauseReason, ready, stopping;
    void initialize();
    void update(float delta);
};

struct LinkBattleSessionFlagView {
    unsigned char header[0x1b818];
    unsigned int selectedControl;
};

struct LinkEntry : Control {
    virtual ~LinkEntry();
    int available() { return status(); }
};

struct LinkEntrySlot : LinkEntry {
    unsigned char payload[136];
    virtual ~LinkEntrySlot();
};

struct LinkEntryBank {
    unsigned char data[0x1adb8];
    LinkEntrySlot slots[8];
};

struct LinkRaceOwner {
    unsigned char settings[132];
    RaceEventQueue events;
};

struct LinkBattleSession {
    void *dispatch;
    LinkRaceOwner *owner;
    unsigned char race[GT3_LINK_BATTLE_POLL_END - 8];
    int pauseReason;
    int inputsReady;
    void requestPause() { post__14RaceEventQueueiii(&owner->events, 1, 0, 0); }
};

struct LinkPauseScreen {
    int elapsedFrames, timeoutFrames;
    virtual ~LinkPauseScreen();
    virtual void reset();
    virtual int update(Control *control, void *organization);
    virtual void draw(Surface *surface, void *organization, ShotView *view);
};

struct LinkBattlePauseView {
    enum LinkState { Running, Pausing, Resuming, Disconnected };
    unsigned char ps2Storage[sizeof(RacePS2Base)];
    LinkPauseScreen *pause;
    unsigned char basicTail[0xc8c0 - sizeof(RacePS2Base) - 4];
    unsigned char battleState[GT3_LINK_BATTLE_STATE_END - 0xc8c0];
    int linkState;
    int pauseReason;
    unsigned char reservedLink[4];
    int pauseRequested;
    RacePS2Base *ps2() { return reinterpret_cast<RacePS2Base *>(this); }
    void drawLinkWarning() __asm__("drawLinkWarning__Fv");
};

struct LinkBattleGridCount {
    unsigned char header[4216];
    unsigned int count;
};

struct LinkBattleGridSlot {
    unsigned char header[0x1058];
    unsigned int value;
};

static inline void attachLinkOverlay(unsigned char *display, void *overlay) {
    *reinterpret_cast<void **>(display + 28) = overlay;
}

static inline Control *localInput(void *race) {
    return linkBattleSessionFlag(reinterpret_cast<unsigned int>(race));
}

static inline RaceEventQueue *raceEvents(LinkBattlePauseView *race) {
    return static_cast<RaceOrganization *>(race->ps2()->organization)->events();
}

LinkBattleInfoCtor::LinkBattleInfoCtor() {
    dispatch = reinterpret_cast<const unsigned int *>(LinkBattleInfoDispatch);
    category = EquippedRaceCategory;
    const LinkRaceSettings *link = &gt2k_game::getGameStatus()->linkView.link;
    int start = link->start;
    int laps = link->laps;
    settings.words[0] = start;
    settings.words[1] = laps;
    int second = link->rules[1];
    int first = link->rules[0];
    settings.words[2] = first;
    settings.words[3] = second;
    settings.words[4] = link->rules[2];
    settings.words[5] = link->rules[3];
}

void RaceLinkBattleInformation::destroySlot(int flags) {
    RaceInfoHeader *object = reinterpret_cast<RaceInfoHeader *>(this);
    object->dispatch = reinterpret_cast<const unsigned int *>(LinkBattleInfoDispatch);
    destroyEightPlayerInfo(object, flags);
}

RaceEntryBase *createLinkBattleEntries() {
    return new RaceEntryPS2();
}

void RaceLinkBattleInformation::prepareEntry(LinkGridEntry *entry) {
    int index = entry->index;
    LinkSettings *settings = &gt2k_game::getGameStatus()->linkOptions()->players[index];
    if (isPortInPrimaryGroup(index)) {
        RaceBattleDriver *driver = &drivers[index];
        LinkCarSpec *car = &entry->car;
        car->setCarId(driver->carId);
        car->setColorId(g_carColorDatabase.getColorId(car->carId(), driver->colorIndex));
        entry->first = driver->options[0];
        car->port = 256 + index;
        entry->second = driver->options[1];
        entry->setting = settings->setting;
        entry->third = driver->options[2];
        entry->assist = settings->assist;
        entry->enabled = settings->enabled != 0;
    } else {
        appendLinkBattleGridSlot(reinterpret_cast<unsigned int>(this), index);
    }
}

void LinkBattleInfo::prepareGrid(LinkRace *race) {
    RaceInformation::setGridSeed(getPortStatus());
    LinkEntries *grid = race->entries;
    prepareOpponents(race, opponents, opponentCount);
    reinterpret_cast<RaceOrganization *>(race)->resetGrid();
    int *positions = static_cast<int *>(__builtin_alloca(grid->count * sizeof(int)));
    int player = 0;
    int opponent = linkedPortCount();
    int i;
    for (i = 0; i < grid->count; ++i) {
        positions[i] = isPortInPrimaryGroup(i) ? player++ : opponent++;
    }
    for (i = 0; i < grid->count; ++i) race->entries->cars[i]->grid = positions[i];
}

unsigned long linkBattleResolvedEventId(unsigned int info) {
    unsigned long overrideId, resolved;

    overrideId = reinterpret_cast<LinkBattleOverrideId *>(info)->overrideId;
    if (overrideId != 0) {
        resolved = overrideId;
    } else {
        resolved = resolveRaceInformationId(info);
    }
    return resolved;
}

void setLinkBattleCategory(void *info, unsigned long key) {
    LinkBattleInfoLayout *p = static_cast<LinkBattleInfoLayout *>(info);
    p->categoryKey = key;
    int type = raceCategoryType(reinterpret_cast<RaceDatabaseView *>(info), key);
    if (type == 2) {
        p->type = type;
    }
}

LinkBattleInputRaw::LinkBattleInputRaw() {
    constructRaceInputHeaderRaw(this);
    dispatch = reinterpret_cast<const unsigned int *>(linkBattleInputDispatch);
}

void RaceLinkBattleInput::destroySlot(int flags) {
    reinterpret_cast<LinkBattleInputRaw *>(this)->dispatch = reinterpret_cast<const unsigned int *>(linkBattleInputDispatch);
    destroyRaceInputHeaderRaw(this, flags);
}

void RaceLinkBattleInput::sample() {
}

unsigned char *RaceLinkBattleInput::nodeInputBlock() {
    return node->input;
}

unsigned char *RaceLinkBattleNodeInput::nodeInputBlock() {
    return record->input;
}

DEFINE_RACE_ALLOCATION(RaceLinkBattle)

const char *RaceLinkBattle::className() {
    return "RaceLinkBattle";
}

RaceLinkBattle *RaceLinkBattle::create() {
    return new RaceLinkBattle();
}

RaceLinkBattle *RaceLinkBattle::construct(void *memory) {
    return ::new (memory) RaceLinkBattle();
}

LinkConstruction::LinkConstruction() : dynamics(dispatch = reinterpret_cast<const unsigned int *>(LinkBattleModeDispatch)) {
    LinkOptions *options = gt2k_game::getGameStatus()->linkOptions();
    race_basic_set_display_layout__FPv(this, "RACE_MODE_SINGLE");
    conductor = &dynamics;
    portIndex = localPortIndex();
    portMode = gt2k_menu::activePortMode;
    if (!portMode) {
        LinkLocalInput *input = &local;
        reinterpret_cast<LinkBattleState *>(this)->setStatus(reinterpret_cast<int>(input));
        input->settings = &options->players[portIndex];
        controlRegistry.add(localInput(this), 20);
    } else {
        configurePorts();
    }
    for (int i = 0; i < 8; ++i) {
        LinkNodeInputSlot *input = &nodes[i];
        input->node = &options->players[i];
        controlRegistry.add(reinterpret_cast<Control *>(input), 12 + i);
        attachGhostSlot(&input->replay, i);
    }
    race_basic_set_display(this, &display);
}

void destroyLinkBattleMode(void *race, int flags) {
    LinkBattleLayout *p = static_cast<LinkBattleLayout *>(race);
    p->dispatch = reinterpret_cast<const unsigned int *>(LinkBattleModeDispatch);
    if (localInput(race) == reinterpret_cast<Control *>(p->localInput))
        controlRegistry.remove(localInput(race));
    for (int i = 0; i < 8; ++i)
        controlRegistry.remove(reinterpret_cast<Control *>(&p->nodes[i]));
    destroyRaceDisplay(reinterpret_cast<DisplayHeader *>(p->display), 2);
    destroyReplayPauseRaw(p->replayPause, 2);
    destroyRacePauseRaw(p->pause, 2);
    p->results.close();
    if (p->nodes) {
        LinkNodeControl *end = &p->nodes[8];
        while (p->nodes != end)
            reinterpret_cast<BattleControl *>(--end)->release(0);
    }
    reinterpret_cast<RaceLinkBattleInput *>(p->localInput)->RaceLinkBattleInput::destroySlot(2);
    destroyLinkBattleBase(reinterpret_cast<DisplayHeader *>(race), 0);
    if (flags & 1)
        RaceLinkBattle::operator delete(race, sizeof(RaceLinkBattle));
}

int linkBattleQuery5(const RaceLinkBattle *) { return 1; }

void LinkRaceSession::initialize() {
    int connected = portReadyCount;
    results.setPort(localPort);
    int multiScreen = mode != 0;
    int playback;
    if (!multiScreen && connected) {
        playback = 1;
        hud.enableReplay();
    } else {
        playback = 0;
    }
    race_basic_init(this, playback);
    if (playback != 1) {
        race_basic_set_pause_obj(this, pause);
        race_basic_set_result_obj(this, reinterpret_cast<unsigned char *>(&results));
    } else {
        replay.attach(reinterpret_cast<RaceOrganization *>(race));
        race_basic_set_pause_obj(this, reinterpret_cast<unsigned char *>(&replay));
        race_basic_set_result_obj(this, 0);
    }
    stopping = 0;
    state = 0;
#if GT3_REVISED_HUD_EVENTS
    display->setCurrentCar(localPort);
#endif
    LinkDisplayEvents *owner = race;
    ShotBank *shots = camera();
    if (multiScreen) {
        setGhostLock(reinterpret_cast<GhostEntry *>(input()), 0);
        initializeShotView(&shots->channels[shots->current].selection, driver, 0);
        shots->setLayout(&layout);
        display->setFlag0(shots->primaryRear());
        display->setFlag1(shots->secondaryRear());
        display->setFlag2(shots->primaryFront());
        display->setFlag3(shots->secondaryFront());
        display->setFlag4(secondaryFrontActive(shots));
    } else if (!connected) {
        setGhostLock(reinterpret_cast<GhostEntry *>(input()), 0);
        initializeShotView(&shots->channels[shots->current].selection, localPort, 0);
    } else {
        setGhostLock(reinterpret_cast<GhostEntry *>(input()), 1);
        initializeShotView(&shots->channels[shots->current].selection, owner->entries->leader->index, 0);
    }
    startLinkWorker();
}

void updateLinkBattleOverlay(void *race) {
    unsigned char *r = reinterpret_cast<unsigned char *>(race);
    void *overlay = r + 0x1b81c;
    updateRecordOverlay(overlay, *reinterpret_cast<void **>(r + 4));
    setResultArcadeIcons(reinterpret_cast<unsigned int>(r + 0x299f8), reinterpret_cast<unsigned int>(overlay));
    attachLinkOverlay(r + 0x2ab38, 0);
}

void shutdownLinkBattle(void *race) {
    requestPortStart();
    requestRacePs2BaseStop(race);
}

void finalizeLinkBattle(void *race) {
    race_basic_finalize(race);
    finalizeLinkNetworkState();
}

void LinkBattleState::setStatus(int value) { status = value; }

Control *linkBattleSessionFlag(unsigned int race) {
    return reinterpret_cast<Control *>(
        reinterpret_cast<LinkBattleSessionFlagView *>(race)->selectedControl);
}

void *findLinkEntry(LinkEntryBank *bank, int id) {
    if (id >= 256) {
        LinkEntrySlot *slot = &bank->slots[(unsigned int)(id - 256)];
        if (slot->available()) return slot;
    }
    return &defaultRaceInput;
}

int pollLinkBattle(LinkBattleSession *session) {
    static int waitFrames __asm__("waitFrames.15");
    if (!pollRaceScene(reinterpret_cast<char *>(session))) {
        if (isPortResyncPending()) ++waitFrames;
        if (waitFrames > 600) {
            waitFrames = 0;
            ilink::requestPoll();
        }
        session->inputsReady = 0;
    } else {
        waitFrames = 0;
        session->pauseReason = connectionState();
        if (session->pauseReason == 2 || session->pauseReason == 3) {
            session->inputsReady = 1;
            session->requestPause();
        } else {
            session->inputsReady = exchangeLinkedInputs(&controlRegistry);
        }
    }
    return session->inputsReady;
}

void LinkRaceSession::update(float delta) {
    reinterpret_cast<FrameController *>(this)->updateEffects(delta);
    race->updateStart();
    if (isPortHandshakeComplete())
        post__14RaceEventQueueiii(race->queue, 1, 0, 0);
    display->setPreviewCar(driverIndex());
    display->advance();
    display->setVisibleMode(reinterpret_cast<RaceShotModeView *>(camera()->channels[0].view)->mode());
    if (result) {
        LinkDisplayEvents *owner = race;
        result->advance(owner, input());
    }
    race->drain();
    if (!portReadyCount && (input()->pressed() & 0x10)) {
        stopping = 1;
        requestPortStop();
    }
}

RaceModeRegistration RaceLinkBattleRegistration = { 0, 0 };

void drawLinkWarning() {
    pglEnable(6);
    pglColor(0x40000010);
    drawLinkBackdrop(320.0f, 300.0f, 300.0f, 80.0f);
    selectDisplayFont(&hudFontDisplay, "sw_20");
    displayPackedColor(&hudFontDisplay, 0x804040ff);
    placeDisplayTextInt(&hudFontDisplay, 320, 300);
    displayTextFlags(&hudFontDisplay, 15);
    displayFormatted(&hudFontDisplay, RaceDisplayTranslations[3]);
    displayTextFlags(&hudFontDisplay, 0);
}

void drawLinkConfirmation() {
    pglEnable(6);
    pglColor(0x40000010);
    drawLinkBackdrop(320.0f, 300.0f, 380.0f, 80.0f);
    selectDisplayFont(&hudFontDisplay, "sw_20");
    displayPackedColor(&hudFontDisplay, 0x8040ff40);
    placeDisplayTextInt(&hudFontDisplay, 320, 300);
    displayTextFlags(&hudFontDisplay, 15);
    displayFormatted(&hudFontDisplay, RaceDisplayTranslations[4]);
    displayTextFlags(&hudFontDisplay, 0);
}

void race_link_battle_handle_pause(void *object, int target) {
    LinkBattlePauseView *race = static_cast<LinkBattlePauseView *>(object);
    switch (race->linkState) {
    case LinkBattlePauseView::Disconnected:
        race->drawLinkWarning();
        /* fallthrough */
    case LinkBattlePauseView::Running:
        if (isPortResyncPending() != 0) {
            if (race->pauseRequested != 0) {
                race->pauseReason = 1;
                race_basic_set_paused(race, 1);
                race->ps2()->pauseSound();
                race->linkState = LinkBattlePauseView::Pausing;
                race->pauseRequested = 0;
            } else {
                if (isPortHandshakeComplete() != 0)
                    raceEvents(race)->post(1, 0, 0);
                int reason = connectionState();
                race->pauseReason = reason;
                if (reason != 0) {
                    if (reason != 1) {
                        race->linkState = LinkBattlePauseView::Disconnected;
                        raceEvents(race)->post(1, 0, 0);
                    }
                    race->linkState = LinkBattlePauseView::Resuming;
                    if (race->pauseReason != 3)
                        race->ps2()->pauseSound();
                }
            }
        }
        break;
    case LinkBattlePauseView::Pausing: {
        if (linkReady() == 0) {
            raceEvents(race)->post(1, 0, 0);
            race->linkState = LinkBattlePauseView::Disconnected;
        }
        switch (race->pause->update(race->ps2()->playerControl(), race->ps2()->organization)) {
        case PauseTimedOut:
            break;
        case PauseExit:
            requestPortStart();
            /* fallthrough */
        case PauseContinue:
            race->linkState = LinkBattlePauseView::Resuming;
            break;
        }
        void *organization = race->ps2()->organization;
        ShotBank *shots = reinterpret_cast<ShotBank *>(race->ps2()->cameras());
        race->pause->draw(reinterpret_cast<Surface *>(target), organization, shots->channels[0].view);
        break;
    }
    case LinkBattlePauseView::Resuming:
        if (linkReady() == 0) {
            raceEvents(race)->post(1, 0, 0);
            race->linkState = LinkBattlePauseView::Disconnected;
        } else if (resumePortTransfer() != 0) {
            if (isPortHandshakeComplete() != 0)
                raceEvents(race)->post(1, 0, 0);
            race->linkState = LinkBattlePauseView::Running;
            switch (race->pauseReason) {
            case 1:
                race_basic_set_paused(race, 0);
                /* fallthrough */
            case 0:
            case 2:
                race->ps2()->startSound();
                break;
            }
        }
        break;
    }
}

void processLinkBattleCourse(void *race, void *arg) {
    processBasicRaceCourse(reinterpret_cast<RaceBasic *>(race), arg);
    race_link_battle_handle_pause(race, reinterpret_cast<int>(arg));
}

void LinkConstruction::configurePorts() {
    // Driver ports precede the additional screens in each display layout.
    int screen = portIndex - linkedPortCount();
    LinkOptions *options = gt2k_game::getGameStatus()->linkOptions();
    int isDriver = screen < 0;
    viewFlags = 0x100;
    switch (portMode) {
    case 3:
        driverIndex = 0;
        if (isDriver) {
            setView(0, 0, 0, 0);
        } else {
            setView(1, 2, 0, 0);
        }
        break;
    case 4:
    case 5:
        row = 0;
        rows = 0;
        if (!isDriver) {
            column = (screen & 1) ? 2 : 1;
            columns = 2;
            driverIndex = screen >= 2;
        } else {
            column = 0;
            columns = 0;
            driverIndex = portIndex;
        }
        break;
    case 2:
        row = 0;
        rows = 0;
        driverIndex = 0;
        switch (screen) {
        case -1:
            column = 0;
            columns = 0;
            viewFlags |= 1;
            break;
        case 0:
            column = 0;
            columns = 0;
            viewFlags |= 2;
            break;
        case 1:
            column = 1;
            columns = 2;
            viewFlags |= 1;
            break;
        case 2:
            column = 2;
            columns = 2;
            viewFlags |= 1;
            break;
        case 3:
            column = 1;
            columns = 2;
            viewFlags |= 2;
            break;
        case 4:
            column = 2;
            columns = 2;
            viewFlags |= 2;
            break;
        }
        break;
    case 1:
        column = 0;
        columns = 0;
        row = 0;
        rows = 0;
        driverIndex = 0;
        viewFlags &= ~0x100;
        viewFlags |= isDriver ? 1 : 2;
        break;
    case 6:
        column = 0;
        columns = 0;
        driverIndex = 0;
        viewFlags &= ~0x100;
        if (!isDriver) {
            row = 1;
            rows = 2;
        } else {
            row = 0;
            rows = 0;
        }
        break;
    case 7:
        driverIndex = 0;
        switch (screen) {
        case -1:
            setView(0, 0, 0, 0);
            break;
        case 0:
            setView(1, 2, 0, 0);
            break;
        case 1:
            setView(0, 0, 1, 2);
            break;
        case 2:
            setView(1, 2, 1, 2);
            break;
        }
        break;
    case 8:
        driverIndex = 0;
        viewFlags |= 0x10;
        switch (screen) {
        case -1:
            setView(0, 0, 0, 0);
            break;
        case 0:
            setView(1, 2, 0, 0);
            break;
        case 1:
            setView(2, 2, 0, 0);
            break;
        case 2:
            setView(1, 3, 0, 0);
            break;
        case 3:
            setView(2, 3, 0, 0);
            break;
        }
        break;
    case 9:
        driverIndex = 0;
        switch (screen) {
        case -1:
            setView(0, 0, 0, 0);
            break;
        case 0:
            setView(0, 0, 1, 2);
            break;
        case 1:
            setView(1, 2, 0, 0);
            break;
        case 2:
            setView(2, 2, 0, 0);
            break;
        case 3:
            setView(1, 2, 1, 2);
            break;
        case 4:
            setView(2, 2, 1, 2);
            break;
        }
        break;
    }
    if (isDriver) {
        LinkLocalInput *input = &local;
        reinterpret_cast<LinkBattleState *>(this)->setStatus(reinterpret_cast<int>(input));
        input->settings = &options->players[portIndex];
        controlRegistry.add(reinterpret_cast<RaceBase *>(this)->playerControl(), 20);
    } else {
        reinterpret_cast<LinkBattleState *>(this)->setStatus(reinterpret_cast<int>(&nodes[driverIndex]));
    }
}

EightPlayerInfo::EightPlayerInfo() : dispatch(reinterpret_cast<const unsigned int *>(EightPlayerDispatch)) {
    for (int i = 0; i < 8; ++i)
        players[i].clear();
    count = 0;
}

void RaceBattleInformationT<8>::destroySlot(int flags) {
    RaceInfoHeader *info = reinterpret_cast<RaceInfoHeader *>(this);
    info->dispatch = reinterpret_cast<const unsigned int *>(EightPlayerDispatch);
    PlayerRecord *first = reinterpret_cast<EightPlayerInfo *>(info)->players;
    if (first) {
        PlayerRecord *end = first + 8;
        while (first != end)
            (--end)->~PlayerRecord();
    }
    destroyRaceInformation(info, flags);
}

unsigned int appendLinkBattleGridSlot(unsigned int info, unsigned int slotIndex) {
    LinkBattleGridCount *grid = reinterpret_cast<LinkBattleGridCount *>(info);
    unsigned int count = grid->count;
    LinkBattleGridSlot *slot =
        reinterpret_cast<LinkBattleGridSlot *>(reinterpret_cast<unsigned int *>(grid) + count);
    slot->value = slotIndex;
    grid->count = count + 1;
    return static_cast<unsigned long>(reinterpret_cast<unsigned int>(slot));
}

LinkBattleBaseCtor::LinkBattleBaseCtor() {
    dispatch = reinterpret_cast<const unsigned int *>(LinkBattleBaseDispatch);
}

void destroyLinkBattleBase(DisplayHeader *object, int flags) {
    reinterpret_cast<ModeDispatchHeader *>(object)->dispatch = LinkBattleBaseDispatch;
    race_basic_dtor(object, 0);
    if (flags & 1) RaceBasic::operator delete(object, sizeof(RaceBasic));
}

RaceModeDescriptor RaceLinkBattleDescriptor = {
    "RaceLinkBattle", sizeof(RaceLinkBattle),
    reinterpret_cast<void *(*)()>(&RaceLinkBattle::create),
    reinterpret_cast<void *(*)(void *, unsigned int)>(&RaceLinkBattle::construct)
};

void registerRaceLinkBattle() {
    RaceLinkBattleRegistration.link(&RaceLinkBattleDescriptor);
}

extern "C" void linkBattleModeNoop(void) {
}

extern const VirtualSlot LinkBattleModeDispatch[] = {
    VIRTUAL_SLOT(__tf14RaceLinkBattle),
    VIRTUAL_SLOT(destroyLinkBattleMode__FPvi),
    VIRTUAL_SLOT(update__8RaceBase),
    VIRTUAL_SLOT(drawRacePs2BaseFrame__FPvi),
    VIRTUAL_SLOT(prepareRacePs2BaseCourseFrame__FPv),
    VIRTUAL_SLOT(menuMemory__8RaceBase),
    VIRTUAL_SLOT(linkBattleQuery5__FPC14RaceLinkBattle),
    VIRTUAL_SLOT(cameras__8RaceBase),
    VIRTUAL_SLOT(fillReplayHeader__12RecordedRaceP12ReplayHeader),
    VIRTUAL_SLOT(initialize__15LinkRaceSession),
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
    VIRTUAL_SLOT(className__14RaceLinkBattle),
    VIRTUAL_SLOT(linkBattleSessionFlag__FUi),
    VIRTUAL_SLOT(findLinkEntry__FP13LinkEntryBanki),
    VIRTUAL_SLOT(pollLinkBattle__FP17LinkBattleSession),
    VIRTUAL_SLOT(update__15LinkRaceSessionf),
    VIRTUAL_SLOT(updateRacePs2BaseFrame__FPv),
    VIRTUAL_SLOT(linkBattleModeNoop),
    VIRTUAL_SLOT(racePs2BaseUpdateNoop),
    VIRTUAL_SLOT(postRaceFinishEvents__FPv),
    VIRTUAL_SLOT(shutdownLinkBattle__FPv),
    VIRTUAL_SLOT(stop__8RaceBasei),
    VIRTUAL_SLOT(finalizeLinkBattle__FPv),
    VIRTUAL_SLOT(startRacePs2BaseSound__FPv),
    VIRTUAL_SLOT(pauseRacePs2BaseSound__FPv),
    VIRTUAL_SLOT(waitRaceFrame__FPv),
    VIRTUAL_SLOT(fitTires__8RaceBase),
    VIRTUAL_SLOT(racePlayerEntryLeafFlag__FUi),
    VIRTUAL_SLOT(runRace),
    VIRTUAL_SLOT(restartRacePs2BaseIfRequested__FPv),
    VIRTUAL_SLOT(updateLinkBattleOverlay__FPv),
    VIRTUAL_SLOT(drawScene__12RaceViewportP7Surface),
    VIRTUAL_SLOT(race_basic_render_overlay__FPvi),
    VIRTUAL_SLOT(processLinkBattleCourse__FPvT0),
    VIRTUAL_SLOT(drawViewport__12RaceViewportP7Surfaceif),
    VIRTUAL_SLOT(drawRaceScene__FP13RaceSceneView),
    VIRTUAL_SLOT(drawShadows__15RaceScenePassesP7Surfacei),
    VIRTUAL_SLOT(drawCars__15RaceScenePassesP7Surfaceiif),
    VIRTUAL_SLOT(drawReflections__15RaceScenePassesP7Surface),
    VIRTUAL_SLOT(drawCarMeters__15RaceScenePasses),
    VIRTUAL_SLOT(drawMirror__10RaceMirrorP7Surfacei),
    CAR_FRAME_AND_FLARES_SLOTS,
};

extern const VirtualSlot LinkBattleBaseDispatch[] = {
    VIRTUAL_SLOT(__tft11RaceBattleT1i8),
    VIRTUAL_SLOT(destroyLinkBattleBase__FP13DisplayHeaderi),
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
