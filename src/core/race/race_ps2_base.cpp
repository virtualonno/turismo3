#ifdef __GNUG__
#pragma implementation "RacePS2Base.h"
#endif
#define GT3_EMIT_RACE_PS2_BASE_RTTI
#include <float.h>
#include "ee_hw.h"
#include "gt3/compiler.h"
#include "gt3/edition.h"
#include "core/camera/shot_bank.h"
#include "core/graphics/flare.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/scene_emitter.h"
#include "core/graphics/scene_light.h"
#include "core/graphics/surface.h"
#include "core/hud/particle.h"
#include "core/menu/records_menu_arg.h"
#include "core/race/course_resource.h"
#include "core/race/frame_controller.h"
#include "core/race/particle_pool.h"
#include "core/race/race_mode_slots.h"
#include "core/race/race_music.h"
#include "core/race/race_scene_view.h"
#include "core/race/rigid_body.h"
#include "core/race/transition_object.h"
#include "core/system/audio_rpc.h"
#include "core/system/control.h"
#include "core/system/control_registry.h"
#include "core/system/heap_operations.h"
#include "core/system/music.h"
#include "core/system/pdistd_heap.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "game/ErrorEventView.h"
#include "game/RaceBase.h"
#include "race_allocation.h"
#include "race_organization.h"
#include <new>
#include "core/menu/operator_base.h"
#include "core/system/unit_arena.h"
extern UnitArena<64> raceModelArena;
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/race/race_camera_base.h"
#include "game/RaceEntryPS2.h"
#include "game/RacePS2Base.h"
#include "core/menu/operator_list.h"

namespace gameAudio {
void playTrack(int track, int previous, float gain, int mode);
void stopPlayback();
}

struct BodyLists;
struct ShuffleQueue;
struct RaceMusicSelection;

extern BodyResource **bodyTable;
extern void *bodyScene;
extern RaceCourse *bodyCourse;
extern float engineVolume;

void pushRaceMenuHeap();
void popRaceMenuHeap();
void destroyRaceBase(void *, int) __asm__("_$_8RaceBase");
void setGameObject(GameObject *object);
int takeRaceRestartSignal(void *object);
void initializeSceneEmitter(SceneEmitter *emitter, EmitterParticle *particles, int count);
void resetBodies(BodyLists *lists) __asm__("reset__9BodyLists");
void seedMenuRandom(int seed);
void fixupMenuModel();
void selectEngineGain(int replay);
void advanceSceneEmitter(SceneEmitter *emitter);
void updateBodies(BodyLists *list, float step);
void advanceRaceParticles(void *particles, float time);
void updateActivity(EntryActivity *activity) __asm__("setActivitySource__13EntryActivityPv");
gt2k_menu::MusicTrackId *takeNextTrack(ShuffleQueue *queue);
void playRaceTrack(RaceMusicSelection *music, int index, float volume, int mode);
void freeRaceHeapMemory(void *arg);

extern "C" {
int setPageMode(int mode);
void destroyRaceEntryBase(char *entry, int flags);
void destroyRaceBgmBase(void *, int) __asm__("_$_11RaceBGMBase");
void freeRaceHeapMemorySized(void *, unsigned) __asm__("freeRaceHeapMemory__FPv");
void raceSceneViewHook(void);
void updateFrameHookWithDelta(void *, float) __asm__("updateFrameHook__FPv");
void advanceChannels__14CourseResourceif(void *, int, float);
void update__15ParticleManagerPvf(void *, int, float);
void updateFrameController(void *) __asm__("update__15FrameController");
void updateRaceEntrySound(RaceEntryCar *entry, CameraDirectorStorage *cameras, int muteGears);
float raceMusicChannelVolume(struct RaceMusicChannel *channel);
void resetRaceMusic(void *music, float volume) __asm__("reset__9RaceMusicf");
}

extern const VirtualSlot racePS2BaseDispatch[] __asm__("_vt$11RacePS2Base");
extern const VirtualSlot raceBgmPs2Dispatch[] __asm__("_vt$10RaceBGMPS2");
extern const VirtualSlot raceEntryPs2Dispatch[] __asm__("_vt$12RaceEntryPS2");

struct RaceBgmLayout {
    unsigned char pad00[4];
    const VirtualSlot *dispatch;
};

struct RaceStatus {
    unsigned char garage[0x2ff38];
    GarageStatusCopy options;
};

struct RaceDynamics {
    unsigned char state[0xbbb4];
    BodyScene scene;
};

struct SceneLevel {
    int reserved[2];
    float level;
    void setLevel(float value) { level = value; }
};

// The console's race: the shared race plus everything its scene draws and plays.
struct ConsoleRace {
    unsigned char vptr[4];
    void *organization;
    void *dynamics;
    RaceBGMBase *bgm;
    unsigned char baseState[64 - 16];
    CameraDirectorStorage camera;
    int thread, mode, audioMode, active, paused, finished;
    volatile int frameSignal, restartSignal;
    unsigned char baseReserved[32];
    int stopRequested;
    SceneEmitter *emitter;
    EmitterParticle *emitterParticles;
    SceneLevel level;
    unsigned char surface[0x9830 - 0x97d8];
    unsigned char flare[0xbc30 - 0x9830];
    ParticlePool particles;
    unsigned char reservedParticles[0xbc90 - 0xbc30 - sizeof(ParticlePool)];
    ParticleManager sparks;
    unsigned char reservedSparks[0xbca4 - 0xbc90 - sizeof(ParticleManager)];
    unsigned char bodies[0xbcc4 - 0xbca4];
    float fade, fadeDuration;
    unsigned char fading;
    ErrorEventView errors;
    RaceMusic music;

    RaceOrganization *race() const { return static_cast<RaceOrganization *>(organization); }
    RaceCourse *course() const { return race()->course; }
    CourseData *courseData() const { return course()->data; }
    void resetEmitter(int count) { initializeSceneEmitter(emitter, emitterParticles, count); }
    void prepareScene(int playback);
};

struct FrameCamera {
    struct Channel {
        unsigned char data[770];
        unsigned char active;
        unsigned char rest[9408 - 771];
    } channels[4];
    unsigned char tail[984];
    int selected;
};

struct MusicRaceState {
    unsigned char race[0x9784];
    int mode;
    int audioMode;
};

struct MusicOrganization {
    unsigned char settings[60];
    MusicRaceState *race;
    unsigned char state[60];
    int resultOption;
};

struct RacePlayback : RaceBGMBase {
    gameAudio::MusicEntry *track;
    int cycle;
    int positions[32];
    float delays[32];
    int triggered[32];
    float volume;
    unsigned char playlist[1448 - 404];
    unsigned char queue[1040];

    virtual ~RacePlayback();
    MusicOrganization *owner() const { return static_cast<MusicOrganization *>(organization); }
    int useSpecialTrack() const;
    void startGroup(int group, int mode);
    void updateCues();
};

struct RacePs2StatsArrayView {
    unsigned char pad_0[144];
    float field_90[32];
    unsigned int field_110[32];
    unsigned char pad_190[0x9630];
    unsigned int field_97c0;
};

struct RaceMusicModeState {
    unsigned char prefix[0x9784];
    int mode;
};

struct RaceMusicOwner {
    unsigned char prefix[60];
    RaceMusicModeState *state;
};

struct RaceMusicChannel {
    RaceMusicOwner *owner;
    unsigned char state[396];
    float volume;
};

struct RaceAudioOptions {
    int pad00[3];
    int raceBgmEnabled;
    int pad10[17];
    int replayBgmEnabled;
};

struct GameAudioStatus {
    unsigned char prefix[0x2ff38];
    RaceAudioOptions audio;
    RaceAudioOptions *audioOptions() { return &audio; }
};

struct RaceMusicSelection {
    void *organization;
    int reserved;
    gameAudio::MusicEntry *track;
};

struct RaceViewState {
    unsigned char pad0[0xbcc8];
    float scale;
    unsigned char viewData[0xc6f4 - 0xbccc];
    ViewBounds bounds;

    void setScale(float value);
    void setBounds(int x, int y, int width, int height, float depth);
};

DEFINE_RACE_ALLOCATION(RaceEntryPS2)

RaceEntryPS2::RaceEntryPS2() {
    capacity = 7;
    entries = slots;
}

void RaceEntryPS2::destroySlot(int flags) {
    char *entry = reinterpret_cast<char *>(this);
    *reinterpret_cast<const VirtualSlot **>(entry + 28) = raceEntryPs2Dispatch;
    destroyRaceEntryBase(entry, 0);
    if (flags & 1)
        RaceEntryPS2::operator delete(entry, 60);
}

struct RaceBaseRaw {
    const VirtualSlot *dispatch;
    void *organization;
    void *dynamics;
    RaceBGMBase *bgm;
    unsigned char baseData[sizeof(RaceBase) - 16];
    RaceBaseRaw() __asm__("__8RaceBase");
    ~RaceBaseRaw() { destroyRaceBase(this, 0); }
};

struct DepthOfFieldInit : DepthOfField {
    explicit DepthOfFieldInit(const VirtualSlot *) {}
};

struct RacePs2BaseCtor : RaceBaseRaw {
    int stopRequested;
    SceneEmitter *emitter;
    void *sceneBuffer;
    DepthOfFieldInit depthOfField;
    FlareManagerStorage flare;
    ParticlePool particles;
    unsigned char particleState[24];
    ParticleManagerStorage particleManager;
    RigidBodyStorage bodies;
    int padBeforeSceneState, sceneState;
    float fade, fadeDuration;
    int fadeState;
    ErrorEventView errors;
    unsigned char errorState[4];
    RaceMusicStorage music;
    EngineVoices voices;
    ViewBounds bounds;
    RaceInputHeader input;
    unsigned char inputState[48];

    RacePs2BaseCtor() __asm__("initializeRacePS2__FPv");
};

DEFINE_RACE_ALLOCATION(RacePS2Base)

RacePs2BaseCtor::RacePs2BaseCtor()
    : depthOfField(dispatch = racePS2BaseDispatch) {
    controlRegistry.add(&input, 21);
    emitter = static_cast<SceneEmitter *>(pdistd::malloc(64));
    sceneBuffer = pdistd::malloc(25600);
    sceneState = 0;
    bgm = reinterpret_cast<RaceBGMBase *>(&music);
    pushRaceMenuHeap();
}

// Runs the member destructors in reverse order, then the base destructor.
void RacePS2Base::destroySlot(int flags) {
    RacePS2Base *race = this;
    *reinterpret_cast<const VirtualSlot **>(this) = racePS2BaseDispatch;
    popRaceMenuHeap();
    pdistd::free(race->sceneBuffer);
    pdistd::free(race->emitter);
    controlRegistry.remove(&race->input);
    race->input.RaceInputHeader::~RaceInputHeader();
    race->voices.~EngineVoices();
    releaseRaceMusic(&race->music, 2);
    race->errors.ErrorEventView::~ErrorEventView();
    releaseBodies(&race->bodies, 2);
    releaseParticles(&race->particleManager, 2);
    race->particles.~ParticlePool();
    releaseFlares(&race->flare, 2);
    race->depthOfField.workSurface.~Surface();
    destroyRaceBase(race, 0);
    if (flags & 1)
        RacePS2Base::operator delete(race, sizeof(RacePS2Base));
}

#if GT3_RACE_RETRY_PARAMETER
// Runs a race until it ends, and again for as long as the player asks to retry.
void runRaceWithRetry(void *object, int mode, int allowRetry) {
    RacePS2Base *race = static_cast<RacePS2Base *>(object);
    do {
        race->begin(mode);
        race->refreshOverlay();
        setGameObject(race);
        while (race->waitFrame() != 1) {}
        startTransition(1, 1);
        setPageMode(2);
        race->finish();
    } while (allowRetry && race->finished == RACE_ENDED_RETRY);
}
#else
void runDemoRace(void *object, int mode) {
    RacePS2Base *race = static_cast<RacePS2Base *>(object);
    do {
        race->begin(mode);
        race->refreshOverlay();
        setGameObject(race);
        while (race->waitFrame() != 1) {}
        startTransition(1);
        setPageMode(2);
        race->finish();
    } while (race->finished == RACE_ENDED_RETRY);
}
#endif

// Runs the race again from its start once its thread has been told to restart.
int restartRacePs2BaseIfRequested(void *object) {
    RaceBase *race = static_cast<RaceBase *>(object);
    int restarted = 0;
    if (takeRaceRestartSignal(race) == 1) {
        restarted = 1;
        int active = race->active;
        race->active = 0;
        int mode = race->mode;
        int audioMode = race->audioMode;
        race->finish();
        race->begin(mode);
        race->setAudioMode(audioMode);
        race->active = active;
    }
    return restarted;
}

// Readies the course, its loose objects and the music each time a race starts.
void ConsoleRace::prepareScene(int playback) {
    stopRequested = 0;
    reinterpret_cast<RaceBase *>(this)->RaceBase::begin(playback);
    reinterpret_cast<CourseResource *>(courseData())->prepareAndSample();

    RaceCourse *target = course();
    target->field04 = &particles;
    target->effects = reinterpret_cast<CourseEffectManager *>(&sparks);
    target->placementManager = reinterpret_cast<CoursePlacementManager *>(bodies);
    particles.reset();
    particles.setCount(reinterpret_cast<int>(courseData()->texture));
    particles.setSettings(reinterpret_cast<const ParticleSettings *>(courseData()->extension));
    sparks.reset();

    bodyScene = &static_cast<RaceDynamics *>(dynamics)->scene;
    bodyCourse = course();
    bodyTable = courseData()->bodies->entries;
    resetBodies(reinterpret_cast<BodyLists *>(bodies));
    course()->addPlacements();

    SceneLightBlock *lights = courseData()->extension;
    seedMenuRandom(0x7f7f7f7f);
    resetEmitter(lights->emitterCount);
    lights->applyEmitter(emitter);
    level.setLevel(9.0f);
    errors.clear();
    fixupMenuModel();

    GarageStatusCopy *options = &reinterpret_cast<RaceStatus *>(gt2k_game::getGameStatus())->options;
    music.copyPlaylist(options->playlist);
    music.copySavedPlaylist();
    selectEngineGain(mode != 0);
    engineVolume = 1.0f;
    fadeDuration = 1.0f;
    fade = 0.0f;
    fading = 0;
}

extern "C" void racePs2BaseNoop(void) {}

void closeRaceScene(RaceSceneView *view) {
    raceSceneViewHook();
    reinterpret_cast<RaceBase *>(view)->RaceBase::finish();
    (*view->course->scene)->lights->disableAllLights();
    RaceViewSettings *saved = reinterpret_cast<RaceViewSettings *>((char *)gt2k_game::getGameStatus() + 0x30160);
    view->music.saveTo(saved);
}

void startRacePs2BaseSound(void *object) {
    RacePS2Base *race = static_cast<RacePS2Base *>(object);
    race->RaceBase::startSound();
    race->voices.start();
}

void pauseRacePs2BaseSound(void *object) {
    RacePS2Base *race = static_cast<RacePS2Base *>(object);
    race->RaceBase::pauseSound();
    race->voices.stop();
}

int pollRaceScene(char *view) {
    if (*reinterpret_cast<int *>(view + 0x97c0)) {
        reinterpret_cast<RaceBase *>(view)->end();
        return 0;
    }
    if (reinterpret_cast<Control *>(view + 0xc708)->Control::buttons() & 0x20000000) return 0;
    reinterpret_cast<ErrorEventView *>(view + 0xbcd0)->flush(*reinterpret_cast<RaceErrorSource **>(view + 4));
    return reinterpret_cast<RaceBase *>(view)->RaceBase::pollEvents();
}

void FrameController::updateEffects(float time) {
    // The slot-30 forwarder passes the frame delta through in the first FP argument.
    updateFrameHookWithDelta(this, time);
    advanceSceneEmitter(emitter);
    advanceChannels__14CourseResourceif(*organization->course, -1, time);
    reinterpret_cast<FlareClass *>(flare)->advance(time);
    advanceRaceParticles(particles, time);
    updateBodies(reinterpret_cast<BodyLists *>(bodies), time);
    FrameCamera *camera = static_cast<FrameCamera *>(get(7));
    update__15ParticleManagerPvf(manager, camera->channels[camera->selected].active, time);
#if GT3_CAR_FRAME_SCENE_PASS
    float remaining = fade - time / duration;
    fade = ee_max_s(remaining, 0.0f);
#endif
}

void updateRacePs2BaseFrame(void *object) {
    RacePS2Base *race = static_cast<RacePS2Base *>(object);
    updateFrameController(race);
    RaceOrganization *organization = static_cast<RaceOrganization *>(race->organization);
    CameraDirectorStorage *cameras = race->cameras();
    if (race->audioMode == 0) {
        pglMatrixMode(0);
        pglLoadIdentity();
        reinterpret_cast<ShotDispatch *>(cameras)->update();
    }
    int count = organization->entryCount();
    for (int i = 0; i < count; ++i) {
        RaceEntryCar *entry = organization->entryAt(i);
        if (race->audioMode == 0)
            updateRaceEntrySound(entry, cameras, race->mode != 0);
        if (entry->hasActivity()) {
            entry->beginFrame(&race->particleManager, 0.0f);
            updateActivity(entry->raceActivity());
        }
    }
    if (race->audioMode == 0)
        race->voices.update(reinterpret_cast<ShotRace *>(organization));
}

extern "C" void racePs2BaseUpdateNoop(void) {}

void requestRacePs2BaseStop(void *object) {
    RacePS2Base *race = static_cast<RacePS2Base *>(object);
    race->RaceBase::requestStop();
    race->stopRequested = 1;
}

// A ghost that has just taken over its pending model draws it for its own car.
void prepareRacePs2BaseCourseFrame(void *object) {
    RaceBase *race = static_cast<RaceBase *>(object);
    static_cast<RaceOrganization *>(race->organization)->courseResource()->prepareTextures();
    RaceOrganization *organization = static_cast<RaceOrganization *>(race->organization);
    if (organization->entryCount() == 2) {
        RaceEntryCar *ghost = organization->entryAt(1);
        if (ghost->activatePendingActivity())
            ghost->drawOwnCar();
    }
}

void *allocRaceHeapMemory(void *size) {
    return pdistdAllocatorAllocate(&raceHeapStorage, (unsigned int)size, 16);
}

void freeRaceHeapMemory(void *arg) {
    pdistdAllocatorFree(&raceHeapStorage, arg);
}

struct RaceBgmBaseRaw {
    void *organization;
    const VirtualSlot *dispatch;
    RaceBgmBaseRaw() __asm__("__11RaceBGMBase");
    ~RaceBgmBaseRaw() { destroyRaceBgmBase(this, 0); }
};

struct RaceBgmCtor : RaceBgmBaseRaw {
    int active;
    int count;
    int tracks[32];
    float levels[32];
    int states[32];
    float volume;
    int volumePad;
    BgmPlaylist current, saved;

    RaceBgmCtor() __asm__("constructRaceBGM__FP13MessageHeader");
};

RaceBgmCtor::RaceBgmCtor() {
    dispatch = raceBgmPs2Dispatch;
    current.reset();
    saved.reset();
    active = 0;
    resetRaceMusic(this, 1.0f);
}

RaceBGMPS2::~RaceBGMPS2() {
}

int RacePlayback::useSpecialTrack() const {
#if GT3_HAS_SPECIAL_BGM_TRACK // Europe never plays the special track.
    if (owner()->race->mode == 2 && owner()->resultOption == 0) return 1;
#endif
    return 0;
}

void RaceMusic::reset(float level) {
    volume = level;
    count = 0;
    for (int i = 0; i < 32; ++i) {
        tracks[i] = 0;
        levels[i] = 0.0f;
        states[i] = 0;
    }
}

void RacePlayback::updateCues() {
    if (!owner()->race->audioMode)
        pdibgm::setVolume(raceMusicChannelVolume(reinterpret_cast<RaceMusicChannel *>(this)));
    int status, loop, ended;
    float time = pdibgm::getStatus(&status, &loop, &ended) + 2.0f / VideoFrameRate;
    for (int i = 0; i < 32; ++i) {
        delays[i] = FLT_MAX;
        triggered[i] = 0;
        if (!track) continue;
        MusicCues *cues = track->cues;
        if (!cues->counts[i]) continue;
        float next = -FLT_MAX;
        if (positions[i] < cues->counts[i]) {
            next = (float)cues->times[i][positions[i]] / cues->rate;
            if (next < time) {
                int position = positions[i];
                triggered[i] = 1;
                positions[i] = position + 1;
                if (positions[i] == cues->counts[i]) next = -FLT_MAX;
            }
        }
        if (next < 0.0f)
            next = (float)cues->times[i][0] / cues->rate + (float)cues->length / cues->rate;
        if (loop != cycle) {
            positions[i] = 0;
            triggered[i] = 1;
            next = (float)cues->times[i][0] / cues->rate;
        }
        delays[i] = next - time;
    }
    if (track && ended && !useSpecialTrack()) {
        play(20, 0);
        loop = cycle;
    }
    cycle = loop;
}

float raceStatsFloatAt(unsigned int param_0, unsigned int param_1) {
    return reinterpret_cast<RacePs2StatsArrayView *>(param_0)->field_90[param_1];
}

ee_u64 raceStatsWordAt(unsigned int param_0, unsigned int param_1) {
    return (int)reinterpret_cast<RacePs2StatsArrayView *>(param_0)->field_110[param_1];
}

extern "C" float raceMusicChannelVolume(RaceMusicChannel *channel) {
    int mode = channel->owner->state->mode;
    int enabled;
    if (mode == 0 || mode == 3) {
        RaceAudioOptions *settings = reinterpret_cast<GameAudioStatus *>(gt2k_game::getGameStatus())->audioOptions();
        enabled = settings->raceBgmEnabled;
    } else {
        RaceAudioOptions *settings = reinterpret_cast<GameAudioStatus *>(gt2k_game::getGameStatus())->audioOptions();
        enabled = settings->replayBgmEnabled;
    }
    return enabled ? channel->volume : 0.0f;
}

void RacePlayback::startGroup(int group, int mode) {
    MusicOrganization *org = owner();
    MusicRaceState *race = org->race;
    float level = raceMusicChannelVolume(reinterpret_cast<RaceMusicChannel *>(this)) != 0.0f ? 1.0f : 0.0f;
    if (race->audioMode) return;
    if (useSpecialTrack()) {
        stop();
        if (group == 20) {
            gameAudio::playTrack(34, 0, level, 0);
            track = gameAudio::trackList(34).items;
            resetRaceMusic(this, level);
        }
        return;
    }
    if (group < 0) {
        stop();
        return;
    }
    if (group == 20) {
        if (org->race->mode == 0)
            level *= 0.5f;
        else
            level *= 0.7f;
    }
    int index = -1;
    if (group == 20) {
        gt2k_menu::MusicTrackId *id = takeNextTrack(reinterpret_cast<ShuffleQueue *>(queue));
        if (id) {
            gt2k_menu::getMusicTrackInfo(id, &index);
            playRaceTrack(reinterpret_cast<RaceMusicSelection *>(this), index, level, 0);
        } else {
            stop();
        }
    } else {
        gameAudio::playTrack(group, -1, level, mode);
        track = 0;
        resetRaceMusic(this, level);
    }
    update();
}

// Group 20 holds the race tracks.
void playRaceTrack(RaceMusicSelection *music, int index, float level, int mode) {
    gameAudio::playTrack(20, index, level, mode);
    int group = 20;
    music->track = &gameAudio::trackList(group).items[index];
    resetRaceMusic(music, level);
}

void RaceMusic::pause() { pdibgm::pause(); }

void RaceMusic::resume() { pdibgm::resume(); }

void stopRaceMusicIfNeeded(void *music) {
    unsigned char *m = reinterpret_cast<unsigned char *>(music);
    unsigned char *race = *reinterpret_cast<unsigned char **>(m);
    unsigned char *state = *reinterpret_cast<unsigned char **>(race + 0x3c);
    if (*reinterpret_cast<int *>(state + 0x9788) == 0) {
        gameAudio::stopPlayback();
    }
    *reinterpret_cast<int *>(m + 8) = 0;
    reinterpret_cast<RaceMusic *>(music)->reset(1.0f);
}

ee_u64 racePs2StatsWord97c0(unsigned int param_0) {
    return (int)reinterpret_cast<RacePs2StatsArrayView *>(param_0)->field_97c0;
}

ee_u64 racePs2ParticlePoolPtr(unsigned int param_0) {
    return (int)(param_0 + 0x9830);
}

ee_u64 racePs2InputOffsetBca4(unsigned int param_0) {
    return (int)(param_0 + 0xbca4);
}

ee_u64 racePs2InputOffsetBc90(unsigned int param_0) {
    return (int)(param_0 + 0xbc90);
}

ee_u64 racePs2InputOffsetBc30(unsigned int param_0) {
    return (int)(param_0 + 0xbc30);
}

void RaceViewState::setScale(float value) { scale = value; }

void RaceViewState::setBounds(int x, int y, int width, int height, float depth) {
    const float verticalScale = VIDEO_VERTICAL_SCALE;
    ViewBounds *view = &bounds;
    view->left = x - width / 2;
    view->top = (y - height / 2) * verticalScale;
    view->width = width;
    view->height = height * verticalScale;
    view->depth = depth;
}
