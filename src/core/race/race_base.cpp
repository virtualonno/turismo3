#pragma implementation "race_allocation.h"
#include <string.h>
#include "gt3/compiler.h"
#include "core/garage/save_summary.h"
#include "core/graphics/scene_light.h"
#include "core/hud/race_lap_time.h"
#include "core/menu/interrupt_lock.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/frame_controller.h"
#include "core/race/ghost_view.h"
#include "core/race/race_database.h"
#include "core/race/race_entry.h"
#include "core/race/race_event_ids.h"
#include "core/race/race_event_queue.h"
#include "core/race/race_input.h"
#include "core/race/race_mode_registry.h"
#include "core/race/replay_header.h"
#include "core/race/show_room_car.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "game/RaceBase.h"
#include "game/RaceBGMBase.h"
#include "race_allocation.h"
#include "race_organization.h"
#include "core/system/unit_arena_64.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/race/race_camera_base.h"
#include <new>
#include "core/system/rtti_runtime.h"

namespace Serialize {
struct ReplayContext;
void setReplayContext(ReplayContext *context);
}

namespace gt2k_menu {
int isAlwaysTrue();
}

struct CarEquipmentState;
struct EntryParts;
struct ReplayCarState;

extern float engineVolume;
extern int engineMuted;
extern unsigned char defaultEntryLabel[];

extern "C" {
int GetThreadId();
int SleepThread();
int WakeupThread(int thid);
void attachRaceLimits(DynamicsConductor *race, RaceFreeRun *state);
void *identityCarModelPtr(void *modelState);
void initCourseLightsNoop(SceneLightBlock *lights);
void finishGhostRecordings(RaceFreeRun *race);
void updateCourseNoop(void *, float);
void updateCourseLightsNoop(void *);
void *gameObjectTypeInfo() __asm__("__tf10GameObject");
extern int gameObjectTypeInfoObj[2] __asm__("__ti10GameObject");
}

void destroyGameObject(GameObject *object, int flags) __asm__("_$_10GameObject");
void resetCameraDirector(CameraDirectorStorage *cameras, void *race, int car)
    __asm__("reset__8ShotBankP8ShotRacei");
void exchangeRaceBgmInstrumentAddress(void);
void raceEntryPrepareSound(RaceEntryCar *entry);
void processModelReads();
void updateRaceCameras(void *cameras, RaceOrganization *organization, void *dynamics);
void attachGhosts(void *ghosts, RaceBase *race) __asm__("attachGhosts__17GhostOrganizationP11GhostSource");
CarEquipmentState *copyEquipment(CarEquipmentState *dest, const CarEquipmentState *src);
void loadReplayEquipment(ReplayCarState *car, const unsigned char *data);
void setGhostLock(GhostEntry *entry, int locked);
void selectEngineGain(int replay);
void advanceRaceDynamics(void *, int) __asm__("updateReplayCars__FP17DynamicsConductori");
int raceCategoryType(RaceDatabaseView *db, unsigned long key);
int selectUpperTireStage(EntryCarSpec *car);
int ensureTireStage12(EntryParts *car);
int tireStage12(const void *car);
int takeRaceRestartSignal(void *object);
void setRaceFrameSignal(struct RaceFrameState *state, int value);

extern const VirtualSlot raceBaseDispatch[] __asm__("_vt$8RaceBase");

enum DriverOption { DriverOptionOff, DriverOptionOn };

struct ReplayDriverSpec {
    unsigned char equipment[464 + 24];
    int driverMode;
    unsigned char reserved[4];
};

struct ReplayDriver {
    unsigned char links[32];
    ReplayDriverSpec spec;
    RaceLapTime lapTime;
    unsigned char raceData[0x20e0 - 0x210 - sizeof(RaceLapTime)];
    int gridPosition;
    DriverOption driverOptions[REPLAY_DRIVER_OPTIONS];
    unsigned char optionTail[0x2104 - 0x20f8];
    ReplayGridSettings gridSettings;

    int driverOption(int index) const { return driverOptions[index]; }
};

struct ReplayDriverList {
    int count;
    int capacity;
    ReplayDriver **drivers;
};

struct ReplayRace {
    RecordedRaceSettings settings;
    ReplayDriverList *drivers;
    unsigned long eventId;
    void *event;
    unsigned long courseId;
};

class RecordedRace {
    unsigned char m_base[sizeof(RaceBase)];

public:
    void fillReplayHeader(ReplayHeader *header);
};

struct ResultPanelEntry {
    unsigned char header[16];
    ResultPanelEntry *nextRank;
    int index;
    void *car;
    unsigned int reserved;
    EntryCarSpec spec;
    unsigned char pad208[528 - 32 - sizeof(EntryCarSpec)];
    RaceLapTime lapTime;
    unsigned char padAfterLap[4596 - 528 - sizeof(RaceLapTime)];
    int recordTime;
};

struct ResultEntryGroup {
    unsigned int count;
    unsigned int capacity;
    ResultPanelEntry **entries;
    ResultPanelEntry *first;
    ResultPanelEntry *last;
    ResultPanelEntry *leader;
};

struct ResultPanelRace {
    unsigned char header[24];
    ResultEntryGroup *entries;
    unsigned char settings[20];
    unsigned long courseId;
};

struct ReplayModeView {
    void *dispatch;
    ResultPanelRace *race;
};

struct FrameLock {
    unsigned char controls[304];
    int locked;
};

struct FinishEventOrg {
    unsigned char pad00[0x84];
    RaceEventQueue eventQueue;
};

struct FinishEventRace {
    unsigned char pad00[0x04];
    FinishEventOrg *org;
};

struct RaceFrameState {
    unsigned char reserved[0x9798];
    volatile int signal;
};

struct EntryLeafFlag {
    unsigned char base[409];
    unsigned char flag;
};

struct EntryNode24 {
    unsigned char base[24];
    EntryLeafFlag *leaf;
};

struct EntryNode40 {
    unsigned char base[40];
    EntryNode24 *node;
};

struct EntryHandle4 {
    unsigned char base[4];
    EntryNode40 *node;
};

struct RaceModeState {
    unsigned char reserved[0x9784];
    int mode;
    int audioMode;
    int option;
    int status;

    void setMode(int value);
    void setOption(int value);
    void setStatus(int value);
};

struct RacePs2CourseSlotView {
    unsigned int header;
    unsigned char pad_4[124];
    unsigned int lights;
};

struct RacePs2OrgCourseView {
    unsigned char pad_0[56];
    RacePs2CourseSlotView **courseSlot;
};

struct RacePs2BaseFieldView {
    unsigned char pad_0[4];
    RacePs2OrgCourseView *org;
    unsigned int dynamics;
    unsigned int bgm;
    unsigned char pad_10[0x9774];
    unsigned int mode;
    unsigned int audioMode;
    unsigned int active;
    unsigned int paused;
    unsigned int finished;
};

unsigned int RaceModeRegistration::maximumSize = 0;
RaceModeRegistration *RaceModeRegistration::head = 0;

void *createRaceMode(const char *name, void *memory, unsigned int capacity) {
    for (RaceModeRegistration *node = RaceModeRegistration::head; node; node = node->next) {
        if (strcmp(name, node->mode->name) == 0) {
            if (!memory)
                return node->mode->create();
            return node->mode->construct(memory, capacity);
        }
    }
    return 0;
}

void RaceBase::destroy(RaceBase *race, int freeMemory) {
    if (freeMemory)
        delete race;
    else
        race->~RaceBase();
}

RaceModeRegistration *RaceModeRegistration::link(const RaceModeDescriptor *descriptor) {
    next = head;
    mode = descriptor;
    head = this;
    if (maximumSize < descriptor->size)
        maximumSize = descriptor->size;
    return this;
}

DEFINE_RACE_ALLOCATION(RaceBase)

RaceBase::RaceBase() {
    organization = 0;
    dynamics = 0;
    bgm = reinterpret_cast<RaceBGMBase *>(defaultEntryLabel);
    thread = GetThreadId();
    active = 1;
    mode = 0;
    audioMode = 0;
    paused = 0;
    finished = 0;
}

void destroyRaceBase(void *memory, int flags) __asm__("_$_8RaceBase");

void destroyRaceBase(void *memory, int flags) {
    RaceBase *race = static_cast<RaceBase *>(memory);
    *static_cast<const VirtualSlot **>(memory) = raceBaseDispatch;
    releaseCameraDirector(&race->camera, 2);
    destroyGameObject(race, 0);
    if (flags & 1)
        RaceBase::operator delete(race, sizeof(RaceBase));
}

// What modes without ghosts of their own lend to the menus.
static GhostViewStorage sharedGhostView;

RaceMenuMemory *RaceBase::menuMemory() {
    return reinterpret_cast<RaceMenuMemory *>(&sharedGhostView);
}

void RaceBase::keepRecord() {}

void RaceBase::setAudioMode(int value) {
    audioMode = value;
    engineMuted = value;
}

CameraDirectorStorage *RaceBase::cameras() {
    return &camera;
}

extern "C" int raceBaseDefaultQuery(void) {
    return 0;
}

// Puts the whole race back at its start, for the first run and for each restart.
void RaceBase::begin(int playback) {
    RaceOrganization *race = static_cast<RaceOrganization *>(organization);
    frameSignal = 0;
    restartSignal = 0;
    finished = 0;
    Serialize::setReplayContext(reinterpret_cast<Serialize::ReplayContext *>(race));
    bgm->organization = race;
    mode = playback;
    setAudioMode(race->options[1] || race->options[0]);
    paused = 0;
    race->resetStart();
    race->race = this;
    playerControl()->current.mask = 0;
    attachRaceLimits(static_cast<DynamicsConductor *>(dynamics), reinterpret_cast<RaceFreeRun *>(race));
    switch (static_cast<DynamicsConductor *>(dynamics)->unlimitedLaps()) {
    case 0:
        race->startMode = -1;
        break;
    case 1:
        break;
    case 2:
        race->startMode = 3;
        break;
    case 3:
        race->startMode = -1;
        break;
    }
    fitTires();

    int i;
    int count = race->entryCount();
    static_cast<DynamicsConductor *>(dynamics)->carCount = count;
    for (i = 0; i < count; ++i) {
        DynamicsConductor *conductor = static_cast<DynamicsConductor *>(dynamics);
        RaceEntryCar *entry = race->entryAt(i);
        RaceCarPhysics *car = reinterpret_cast<RaceCarPhysics *>(conductor->carAt(i));
        entry->car = car;
        entry->activity.recordCar = car;
        entry->lapTime.reset(playback != 0);
    }

    race->course->load(race->courseId);
    SceneLightBlock *lights = static_cast<RaceOrganization *>(organization)->courseLights();
    int variant = lights->maskBits(0x80000) ? 3 : lights->maskBits(0x8000) != 0;
    for (i = 0; i < count; ++i)
        race->entryAt(i)->configureActivity(variant);

    engineVolume = 1.0f;
    exchangeRaceBgmInstrumentAddress();
    for (i = 0; i < count; ++i)
        raceEntryPrepareSound(race->entryAt(i));
    processModelReads();
    initCourseLightsNoop(static_cast<RaceOrganization *>(organization)->courseLights());
    prepareGhosts();
    for (i = 0; i < count; ++i) {
        race->entryAt(i)->applyActivitySettings();
        race->entryAt(i)->applyActivityDefault();
    }
    processModelReads();
    for (i = 0; i < count; ++i) {
        RaceEntryCar *entry = race->entryAt(i);
        entry->resetActivity();
        static_cast<CarModelState *>(identityCarModelPtr(&entry->activity.modelState))->threshold = 200.0f;
    }

    CameraDirectorStorage *view = cameras();
    resetCameraDirector(view, race, 0);
    updateRaceCameras(view, race, dynamics);
    if (!audioMode)
        view->input = playerControl();
    startSound();
}

void RaceBase::prepareGhosts() {
    RaceOrganization *race = static_cast<RaceOrganization *>(organization);
    attachGhosts(race, this);
    static_cast<DynamicsConductor *>(dynamics)->v23(mode);
    race->processResultEvents();
}

// Describes a finished race for its replay file: the settings, course, first car's times and every entry.
void RecordedRace::fillReplayHeader(ReplayHeader *header) {
    RaceBase *base = reinterpret_cast<RaceBase *>(this);
    memset(header->className, 0, sizeof(header->className));
    memset(header->cars, 0, sizeof(header->cars));
    memset(header->cleared, 0, sizeof(header->cleared));
    header->size = REPLAY_HEADER_SIZE;
    header->magic = REPLAY_MAGIC;
    header->version = REPLAY_VERSION;
    strcpy(header->className, base->className());

    ReplayRace *source = static_cast<ReplayRace *>(base->organization);
    header->settings = source->settings;
    header->eventId = source->eventId;
    header->courseId = source->courseId;
    const RaceLapTime *lapTime = &source->drivers->drivers[0]->lapTime;
    header->totalTime = lapTime->totalTime;
    header->bestTime = lapTime->getBestTime(-1);

    header->carCount = source->drivers->count;
    for (int i = 0; i < header->carCount; ++i) {
        const ReplayDriver *driver = source->drivers->drivers[i];
        ReplayCar *car = &header->cars[i];
        const ReplayDriverSpec *spec = &driver->spec;
        copyEquipment(reinterpret_cast<CarEquipmentState *>(car->equipment),
                      reinterpret_cast<const CarEquipmentState *>(spec->equipment));
        car->gridSettings = driver->gridSettings;
        car->driverMode = spec->driverMode;
        car->gridPosition = driver->gridPosition;
        car->driverOptions[REPLAY_DRIVER_AUTOMATIC] = driver->driverOption(REPLAY_DRIVER_AUTOMATIC);
        car->driverOptions[REPLAY_DRIVER_ASSISTED] = driver->driverOption(REPLAY_DRIVER_ASSISTED);
        car->driverOptions[REPLAY_DRIVER_TIRE_GRADE] = driver->driverOption(REPLAY_DRIVER_TIRE_GRADE);
        car->driverOptions[REPLAY_DRIVER_GHOST] = driver->driverOption(REPLAY_DRIVER_GHOST);
        car->driverOptions[REPLAY_DRIVER_HUMAN] = driver->driverOption(REPLAY_DRIVER_HUMAN);
    }
    header->extraSize = 0;
}

int RaceBase::replaySize() {
    return replayInputSize() + REPLAY_HEADER_SIZE;
}

void saveRaceBaseReplay(void *object, void *replay) {
    RaceBase *race = static_cast<RaceBase *>(object);
    race->fillReplayHeader(replay);
    race->saveReplayInput(replay);
}

extern "C" void fillRaceReplaySummary(ReplayModeView *view, SavedReplaySummary *out) {
    ResultPanelRace *race = view->race;
    ResultEntryGroup *entries = race->entries;
    ResultPanelEntry *entry = entries->entries[0];
    ShowRoomCar car;
    int rpm;
    RaceLapTime *lap = &entry->lapTime;
    car.setup(reinterpret_cast<CarEquipments *>(&entry->spec), 0);
    out->time = lap->totalTime;
    *reinterpret_cast<volatile int *>(&out->laps) = lap->storedCount;
    const volatile unsigned long &carId = entry->spec.id;
    out->carId = carId;
    out->courseId = race->courseId;
    out->power = (float)car.peakPower(&rpm, 0, 0);
}

void RaceBase::loadReplay(void *) {}

void RaceBase::saveReplayInput(void *) {}

int RaceBase::replayInputSize() {
    return 0;
}

int RaceBase::ghostSize() {
    return ghostInputSize() + REPLAY_HEADER_SIZE;
}

void saveRaceBaseGhostReplay(void *object, void *replay) {
    RaceBase *race = static_cast<RaceBase *>(object);
    race->fillReplayHeader(replay);
    race->saveGhostInput(replay);
}

extern "C" void fillTrialReplaySummary(ReplayModeView *view, SavedGhostSummary *out) {
    ResultPanelRace *race = view->race;
    ResultEntryGroup *entries = race->entries;
    ResultPanelEntry *entry = entries->entries[0];
    ShowRoomCar car;
    int rpm;
    car.setup(reinterpret_cast<CarEquipments *>(&entry->spec), 0);
    *reinterpret_cast<volatile int *>(&out->time) = entry->recordTime;
    const volatile unsigned long &carId = entry->spec.id;
    out->carId = carId;
    out->courseId = race->courseId;
    out->power = (float)car.peakPower(&rpm, 0, 0);
    *reinterpret_cast<int *>(&out->weight) = 0;
}

// Enters the replay's first car as the second one on the grid.
void RaceBase::loadGhostCar(void *replay) {
    RaceOrganization *race = static_cast<RaceOrganization *>(organization);
    reinterpret_cast<RaceFreeRun *>(race)->onGhostRecord(2, 0);
    RaceEntryCar *car = race->entryAt(1);
    car->resetRecordActivity();
    loadReplayEquipment(reinterpret_cast<ReplayCarState *>(car),
                        reinterpret_cast<unsigned char *>(static_cast<ReplayHeader *>(replay)->cars));
    car->spec.driverMode = 1;
    car->refreshColorIndex();
}

void RaceBase::loadGhostInput(void *) {}

void RaceBase::saveGhostInput(void *) {}

int raceBaseQuery22(const RaceBase *) { return 0; }

const char *RaceBase::className() const {
    return "<RACE@BASE>";
}

enum { RACE_EVENT_QUIT = 1, RACE_EVENT_FINISH = 4, RACE_EVENT_STOP = 9 };

// The controls of a race that reads no driver, built on first use.
Control *RaceBase::playerControl() {
    static RaceInputHeader raceInput;
    return &raceInput;
}

extern "C" RaceInputHeader *getDefaultRaceInput() {
    return &defaultRaceInput;
}

void RaceBase::update() {
    if (pollEvents()) {
        if (paused == 0)
            advance(1.0f / VideoFrameRate);
        else
            handlePause();
        endFrame();
    }
    if (static_cast<RaceOrganization *>(organization)->takeEvent(RACE_EVENT_STOP))
        requestStop();
}

int RaceBase::pollEvents() {
    RaceBGMBase *music = bgm;
    RaceEventQueue *queue = &static_cast<RaceOrganization *>(organization)->queue;
    queue->tick();
    if (queue->find(RACE_EVENT_QUIT, 0, 1)) {
        requestStop();
        return 0;
    }
    if (queue->find(RACE_EVENT_FINISH, 0, 1))
        postFinishEvents();
    int track;
    if (queue->find(RaceEventQueue::MusicChange, &track, 1)) {
        switch (track) {
        case RACE_MUSIC_STOP:
            music->stop();
            break;
        case RACE_MUSIC_PAUSE:
            music->pause();
            break;
        case RACE_MUSIC_RESUME:
            music->resume();
            break;
        default:
            music->play(track, track == 20);
            break;
        }
    }
    return 1;
}

void updateFrameHook(void *race) {
    static_cast<RaceBase *>(race)->updateFrame();
}

void FrameController::update() {
    RaceOrganization *race = reinterpret_cast<RaceOrganization *>(organization);
    void *camera = get(7);
    RaceBGMBase *bgm = music;
    race->updateCountdown();
    bgm->update();
    if (!audioMode) selectEngineGain(mode != 0);
    updateCourseNoop(organization->course, 1.0f / VideoFrameRate);
    updateCourseLightsNoop((*organization->course)->lights);
    advanceRaceDynamics(dynamics, 0);
    race->processResultEvents();
    if (gt2k_menu::isAlwaysTrue()) {
        updateRaceCameras(camera, race, dynamics);
    } else {
        RaceInputHeader input;
        setGhostLock(reinterpret_cast<GhostEntry *>(&input), static_cast<FrameLock *>(get(26))->locked);
        updateRaceCameras(camera, race, dynamics);
    }
}

void RaceBase::handlePause() {}

void RaceBase::endFrame() {}

void postRaceFinishEvents(void *race) {
    RaceEventQueue *queue = &static_cast<FinishEventRace *>(race)->org->eventQueue;
    queue->post(3, 0, 0);
    queue->post(raceMusicEvent, 20, 0);
}

void RaceBase::requestStop() {}

// Silences the race, closes its recordings and lets the thread that runs it go on.
void RaceBase::end() {
    pauseSound();
    bgm->stop();
    static_cast<DynamicsConductor *>(dynamics)->v27();
    finishGhostRecordings(static_cast<RaceFreeRun *>(organization));
    setRestartSignal(1);
}

void RaceBase::stop(int result) {
    finished = result;
    requestStop();
}

void RaceBase::finish() {
    pauseSound();
}

void RaceBase::startSound() {
    RaceOrganization *race = static_cast<RaceOrganization *>(organization);
    for (int i = 0; i < race->entryCount(); ++i)
        race->entryAt(i)->sound.start();
    race->queue.post(RaceEventQueue::MusicChange, RACE_MUSIC_RESUME, 0);
}

void RaceBase::pauseSound() {
    RaceOrganization *race = static_cast<RaceOrganization *>(organization);
    for (int i = 0; i < race->entryCount(); ++i)
        race->entryAt(i)->sound.stop();
    race->queue.post(RaceEventQueue::MusicChange, RACE_MUSIC_PAUSE, 0);
}

void RaceBase::setRestartSignal(int value) {
    restartSignal = value;
    WakeupThread(thread);
}

int RaceBase::takeFrameSignal() {
    int enabled = disableInterrupts();
    int value = frameSignal;
    frameSignal = 0;
    if (enabled)
        EI();
    return value;
}

void waitRaceFrame(void *race) {
    SleepThread();
    takeRaceRestartSignal(race);
}

void setRaceFrameSignal(RaceFrameState *state, int value) {
    state->signal = value;
}

int takeRaceRestartSignal(void *object) {
    RaceBase *race = static_cast<RaceBase *>(object);
    int enabled = disableInterrupts();
    int value = race->restartSignal;
    race->restartSignal = 0;
    if (enabled)
        EI();
    return value;
}

// Fits the tires the event's category calls for to every car.
void RaceBase::fitTires() {
    RaceOrganization *race = static_cast<RaceOrganization *>(organization);
    RaceDatabaseView *event = reinterpret_cast<RaceDatabaseView *>(race->event);
    switch (raceCategoryType(event, event->categoryId)) {
    case 1:
        for (unsigned int i = 0; i < race->entry->size(); ++i) {
            selectUpperTireStage(&race->entry->at(i)->spec);
            race->entry->at(i)->spec.settingMode();
        }
        break;
    case 2:
        for (unsigned int i = 0; i < race->entry->size(); ++i) {
            ensureTireStage12(reinterpret_cast<EntryParts *>(&race->entry->at(i)->spec));
            tireStage12(&race->entry->at(i)->spec);
        }
        break;
    }
}

ee_u64 racePlayerEntryLeafFlag(unsigned int param_0) {
    return ((EntryHandle4 *)param_0)->node->node->leaf->flag;
}

__asm__(".comm __ti8RaceBase,12,8");

extern "C" {
void slot___tf8RaceBase() __asm__("__tf8RaceBase");
void slot_destroyRaceBase() __asm__("_$_8RaceBase");
void slot_update__8RaceBase() __asm__("update__8RaceBase");
void slot_draw__10GameObjectP13RenderContext() __asm__("draw__10GameObjectP13RenderContext");
void slot_v04__10GameObject() __asm__("v04__10GameObject");
void slot_menuMemory__8RaceBase() __asm__("menuMemory__8RaceBase");
void slot_raceBaseDefaultQuery() __asm__("raceBaseDefaultQuery");
void slot_cameras__8RaceBase() __asm__("cameras__8RaceBase");
void slot_fillReplayHeader__12RecordedRaceP12ReplayHeader() __asm__("fillReplayHeader__12RecordedRaceP12ReplayHeader");
void slot_begin__8RaceBasei() __asm__("begin__8RaceBasei");
void slot_prepareGhosts__8RaceBase() __asm__("prepareGhosts__8RaceBase");
void slot_replaySize__8RaceBase() __asm__("replaySize__8RaceBase");
void slot_saveRaceBaseReplay__FPvT0() __asm__("saveRaceBaseReplay__FPvT0");
void slot_fillRaceReplaySummary() __asm__("fillRaceReplaySummary");
void slot_loadReplay__8RaceBasePv() __asm__("loadReplay__8RaceBasePv");
void slot_saveReplayInput__8RaceBasePv() __asm__("saveReplayInput__8RaceBasePv");
void slot_replayInputSize__8RaceBase() __asm__("replayInputSize__8RaceBase");
void slot_ghostSize__8RaceBase() __asm__("ghostSize__8RaceBase");
void slot_saveRaceBaseGhostReplay__FPvT0() __asm__("saveRaceBaseGhostReplay__FPvT0");
void slot_fillTrialReplaySummary() __asm__("fillTrialReplaySummary");
void slot_loadGhostCar__8RaceBasePv() __asm__("loadGhostCar__8RaceBasePv");
void slot_loadGhostInput__8RaceBasePv() __asm__("loadGhostInput__8RaceBasePv");
void slot_saveGhostInput__8RaceBasePv() __asm__("saveGhostInput__8RaceBasePv");
void slot_raceBaseQuery22__FPC8RaceBase() __asm__("raceBaseQuery22__FPC8RaceBase");
void slot_keepRecord__8RaceBase() __asm__("keepRecord__8RaceBase");
void slot_className__C8RaceBase() __asm__("className__C8RaceBase");
void slot_playerControl__8RaceBase() __asm__("playerControl__8RaceBase");
void slot_getDefaultRaceInput() __asm__("getDefaultRaceInput");
void slot_pollEvents__8RaceBase() __asm__("pollEvents__8RaceBase");
void slot_updateFrameHook__FPv() __asm__("updateFrameHook__FPv");
void slot_update__15FrameController() __asm__("update__15FrameController");
void slot_handlePause__8RaceBase() __asm__("handlePause__8RaceBase");
void slot_endFrame__8RaceBase() __asm__("endFrame__8RaceBase");
void slot_postRaceFinishEvents__FPv() __asm__("postRaceFinishEvents__FPv");
void slot_requestStop__8RaceBase() __asm__("requestStop__8RaceBase");
void slot_stop__8RaceBasei() __asm__("stop__8RaceBasei");
void slot_finish__8RaceBase() __asm__("finish__8RaceBase");
void slot_startSound__8RaceBase() __asm__("startSound__8RaceBase");
void slot_pauseSound__8RaceBase() __asm__("pauseSound__8RaceBase");
void slot_waitRaceFrame__FPv() __asm__("waitRaceFrame__FPv");
void slot_fitTires__8RaceBase() __asm__("fitTires__8RaceBase");
void slot_racePlayerEntryLeafFlag__FUi() __asm__("racePlayerEntryLeafFlag__FUi");
}

extern const VirtualSlot raceBaseDispatch[] __asm__("_vt$8RaceBase");
extern const VirtualSlot raceBaseDispatch[] = {
    VIRTUAL_SLOT(__tf8RaceBase),
    VIRTUAL_SLOT(destroyRaceBase),
    VIRTUAL_SLOT(update__8RaceBase),
    VIRTUAL_SLOT(draw__10GameObjectP13RenderContext),
    VIRTUAL_SLOT(v04__10GameObject),
    VIRTUAL_SLOT(menuMemory__8RaceBase),
    VIRTUAL_SLOT(raceBaseDefaultQuery),
    VIRTUAL_SLOT(cameras__8RaceBase),
    VIRTUAL_SLOT(fillReplayHeader__12RecordedRaceP12ReplayHeader),
    VIRTUAL_SLOT(begin__8RaceBasei),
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
    VIRTUAL_SLOT(className__C8RaceBase),
    VIRTUAL_SLOT(playerControl__8RaceBase),
    VIRTUAL_SLOT(getDefaultRaceInput),
    VIRTUAL_SLOT(pollEvents__8RaceBase),
    VIRTUAL_SLOT(updateFrameHook__FPv),
    VIRTUAL_SLOT(update__15FrameController),
    VIRTUAL_SLOT(handlePause__8RaceBase),
    VIRTUAL_SLOT(endFrame__8RaceBase),
    VIRTUAL_SLOT(postRaceFinishEvents__FPv),
    VIRTUAL_SLOT(requestStop__8RaceBase),
    VIRTUAL_SLOT(stop__8RaceBasei),
    VIRTUAL_SLOT(finish__8RaceBase),
    VIRTUAL_SLOT(startSound__8RaceBase),
    VIRTUAL_SLOT(pauseSound__8RaceBase),
    VIRTUAL_SLOT(waitRaceFrame__FPv),
    VIRTUAL_SLOT(fitTires__8RaceBase),
    VIRTUAL_SLOT(racePlayerEntryLeafFlag__FUi),
};

#define RACE_BASE_OWNER
#include "race_allocation.h"
