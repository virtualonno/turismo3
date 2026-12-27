#include <new>
#include "gt3/compiler.h"
#include "core/camera/battle_focus.h"
#include "core/camera/camera_director.h"
#include "core/camera/camera_options.h"
#include "core/camera/shot_bank.h"
#include "core/camera/shot_channel.h"
#include "core/graphics/pgl_matrix.h"
#include "core/race/camera_slots.h"
#include "core/system/pdistd_random.h"
#include "game/RaceBase.h"
#include <stddef.h>
#include "core/menu/records_menu_arg.h"
#include "core/race/race_volume.h"
#include "core/system/video_mode.h"
#include "core/camera/shot_transition.h"
#include "core/camera/shot_race_events.h"
#include "core/system/control.h"
#include "core/race/slot_flags.h"
#include "core/graphics/pgl.h"
#include "core/camera/shot_car.h"
#include "core/system/rtti_runtime.h"

int onboardTracksCar(ShotView *view, ShotRace *race, CameraTarget *target);
struct CameraSession;
struct CameraLapHistory;
void resetCameraLaps(CameraLapHistory *history, CameraSession *session);
void chooseDemo(int *category, int *variant, float random);
extern "C" void resetGrooveMeter(void *meter);

inline CameraOptions *cameraOptions() {
    return reinterpret_cast<CameraOptions *>(
        reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x2ff38);
}

inline void seedRandom(unsigned *state, unsigned value) { *state = value; }

enum { DemoPlayback = 2 };

inline int playsDemo(const RaceBase *race) { return race->mode == DemoPlayback; }

// The track starts from the origin stored with the course lights.
inline void resetTrack(CameraTrack *track, const SceneLightBlock *lights) {
    track->reset(reinterpret_cast<const CameraOrigin *>(lights));
}

// Each view owns its cleanup if construction of a later view fails.
extern "C" void releaseOnBoardCamera(void *, int);

extern "C" void releaseDualCamera(void *, int) __asm__("releaseDualCamera__FPPCii");
extern "C" void releaseAutomaticCamera(void *, int);
extern "C" void releaseMatrixCamera(void *, int);
extern "C" void releaseFollowCamera(void *, int) __asm__("destroyPasslineCamera");
extern "C" void releaseReplayCamera(void *, int) __asm__("releaseStartingCamera");
extern "C" void releaseCourseCamera(void *, int) __asm__("destroyAutomountCamera");
extern "C" void releaseFixedCamera(void *, int) __asm__("destroyLoggerCamera");
extern "C" void releaseOrbitCamera(void *, int) __asm__("destroyZoomupCamera");
extern "C" void releaseShakeCamera(void *, int);
extern "C" {
extern const void *const cameraDirectorDispatch[];
void releaseCameraMeter(void *meter, int flags);
void destroyCameraBase(void *camera, int flags) __asm__("_$_10CameraBase");
void *__tf10CameraBase(void);
extern int __ti10CameraBase[2];
}

struct CameraDirectorSlotHeader {
    unsigned char reserved[38616];
    unsigned int activeSlot;
};

struct CameraChannelHeader {
    char state[712];
    unsigned seed;
    char reserved[52];
    CameraChannelHeader() : seed(0x87654321) {}
};

struct OnBoardStorage {
    char data[384];
    OnBoardStorage() __asm__("initOnBoardCamera__FP18OnBoardCameraState");
    ~OnBoardStorage() { releaseOnBoardCamera(this, 0); }
};

struct DualStorage {
    char data[5312];
    DualStorage() __asm__("__14DesignerCamera");
    ~DualStorage() { releaseDualCamera(this, 0); }
};

struct FollowStorage {
    char data[320];
    FollowStorage() __asm__("constructPasslineCamera");
    ~FollowStorage() { releaseFollowCamera(this, 0); }
};

struct ReplayStorage {
    char data[320];
    ReplayStorage() __asm__("constructStartingCamera");
    ~ReplayStorage() { releaseReplayCamera(this, 0); }
};

struct AutomaticStorage {
    char data[320];
    AutomaticStorage() __asm__("initAutomaticCamera__FP20AutomaticCameraState");
    ~AutomaticStorage() { releaseAutomaticCamera(this, 0); }
};

struct CourseStorage {
    char data[384];
    CourseStorage() __asm__("constructAutomountCamera");
    ~CourseStorage() { releaseCourseCamera(this, 0); }
};

struct FixedStorage {
    char data[320];
    FixedStorage() __asm__("constructLoggerCamera");
    ~FixedStorage() { releaseFixedCamera(this, 0); }
};

struct MatrixStorage {
    char data[384];
    MatrixStorage() __asm__("initMatrixCamera__FP17MatrixCameraState");
    ~MatrixStorage() { releaseMatrixCamera(this, 0); }
};

struct OrbitStorage {
    char data[384];
    OrbitStorage() __asm__("constructZoomupCamera");
    ~OrbitStorage() { releaseOrbitCamera(this, 0); }
};

struct ShakeStorage {
    char data[512];
    ShakeStorage() __asm__("initShakeCamera");
    ~ShakeStorage() { releaseShakeCamera(this, 0); }
};

struct CameraChannelSetup {
    CameraChannelHeader header;
    OnBoardStorage onboard;
    DualStorage dual;
    FollowStorage follow;
    ReplayStorage replay;
    AutomaticStorage automatic;
    CourseStorage course;
    FixedStorage fixed;
    MatrixStorage matrix;
    OrbitStorage orbit;
    ShakeStorage shake;
    CameraChannelSetup();
};

extern float engineVolume;
class RaceOrganization;
void advanceDemo(ShotBank *, ShotRace *, void *) __asm__("advanceCourseDemo__8ShotBankP8ShotRace");
void advanceCameraLaps(CameraLapHistory *, CameraSession *);
extern "C" void evaluateShot(ShotState *, int);
extern "C" void stepVariableCamera(void *, void *, void *, void *, void *);
void setShotControls(void *, int, int, int, int);
int updateGridShot(ShotBank *, ShotRace *, int, Control *, int);
int updateFollowShot(ShotBank *, ShotRace *, int, Control *, int);
int updateAutomaticShot(ShotBank *, ShotRace *, int, Control *, int);
int updateCarShot(ShotBank *, ShotRace *, int, Control *, int);

struct CameraPad {
    char control[304];
    int mode;
    Control *asControl() { return reinterpret_cast<Control *>(this); }
};

struct SplitViewOptions {
    char settings[80];
    int lockViews;
};

// Drops the blend that the previous frame asked for.
#define CANCEL_BLEND(bank) do { (bank)->mode = ShotBank::NoBlend; } while (0)

// A view without a pad stays on the grid camera and has nothing pressed.
static inline void readCameraPad(CameraPad *pad, int &mode, unsigned &buttons) {
    mode = 0;
    buttons = 0;
    if (pad) {
        mode = pad->mode;
        buttons = pad->asControl()->pressed();
    }
}

CameraChannelSetup::CameraChannelSetup() {}

// One player's set of cameras; every camera is released newest first.
struct CameraChannelStorage {
    unsigned char state[768];
    unsigned char onBoard[384], dual[5312], follow[320], replay[320], automatic[320];
    unsigned char course[384], fixed[320], matrix[384], orbit[384], shake[512];

    CameraChannelStorage() __asm__("__18CameraChannelSetup");
    ~CameraChannelStorage() {
        releaseShakeCamera(shake, 2);
        releaseOrbitCamera(orbit, 2);
        releaseMatrixCamera(matrix, 2);
        releaseFixedCamera(fixed, 2);
        releaseCourseCamera(course, 2);
        releaseAutomaticCamera(automatic, 2);
        releaseReplayCamera(replay, 2);
        releaseFollowCamera(follow, 2);
        releaseDualCamera(dual, 2);
        releaseOnBoardCamera(onBoard, 2);
    }
};

struct CameraDirectorLayout {
    const void *const *dispatch;
    unsigned char pad004[768 - 4];
    CameraChannelStorage channels[4];
    unsigned char pad9600[0x963c - 0x9600];
    unsigned char meter[1];
};

struct CameraDirectorBase {
    const void *const *dispatch;

    ~CameraDirectorBase() { destroyCameraBase(this, 0); }
};

struct CameraDirectorHeader {
    unsigned char pad004[768 - 4];
    CameraDirectorHeader(CameraDirectorBase *base) { base->dispatch = cameraDirectorDispatch; }
};

struct DirectorMeter {
    unsigned char state[156];
    DirectorMeter() __asm__("initDirectorMeter");
    ~DirectorMeter() { releaseCameraMeter(this, 0); }
};

struct DirectorRandom {
    unsigned seed;
    DirectorRandom() : seed(0x87654321) {}
};

struct CameraDirectorSetup : CameraDirectorBase {
    CameraDirectorHeader header;
    CameraChannelStorage channels[4];
    unsigned char pad9600[28];
    DirectorRandom random;
    unsigned char pad9620[28];
    DirectorMeter meter;

    CameraDirectorSetup();
};

void resetCameraDirector(CameraDirectorSetup *, void *, int) __asm__("reset__8ShotBankP8ShotRacei");

CameraDirectorSetup::CameraDirectorSetup() : header(this) {
    resetCameraDirector(this, 0, 0);
}

void releaseCameraDirector(CameraDirectorStorage *storage, int flags) {
    CameraDirectorLayout *director = reinterpret_cast<CameraDirectorLayout *>(storage);
    director->dispatch = cameraDirectorDispatch;
    releaseCameraMeter(director->meter, 2);
    CameraChannelStorage *first = director->channels;
    if (first) {
        CameraChannelStorage *channel = &director->channels[4];
        while (first != channel) {
            --channel;
            channel->~CameraChannelStorage();
        }
    }
    destroyCameraBase(director, flags);
}

void CameraDirectorState::reset() {
    lastCar = -1;
    wipeFrame = 0;
    blendWeight = 0.5f;
    fadeFrame = 0.0f;
    fadeLength = 0.0f;
    fadeScale = 1.0f;
    wipeLength = 0.0f;
    wipeColor = 0.0f;
    wipeMode = 0.0f;
    wipeScale = 1.0f;
    cutFrame = 0.0f;
    cutLength = 0.0f;
    cutColor = 0.0f;
    cutMode = 0.0f;
    blendMode = 0.0f;
    paused = 0;
    replaying = 0;
    showing = 0;
    finished = 0;
    hidden = 0;
    fieldRate = VideoFrameRate;
    enabled = 1;
    active = 1;
    const RaceVolumeOptions *status = reinterpret_cast<const RaceVolumeOptions *>(
        reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x2ff38);
    effectsLevel = status->levels.effects;
    musicLevel = status->levels.music;
    if (effectsLevel < 0.0f)
        effectsLevel = 0.0f;
    if (effectsLevel > 1.0f)
        effectsLevel = 1.0f;
    if (musicLevel < 0.0f)
        musicLevel = 0.0f;
    if (musicLevel > 1.0f)
        musicLevel = 1.0f;
    engineVolume = 1.0f;
    cueFrame = 0;
    demoCar = 0;
    demoFrame = 0;
}

void ShotBank::fullWidthViewport() {
    computeViewport();
    viewport[0] = -320.0f;
    viewport[1] = 320.0f;
}

void ShotBank::computeViewport() {
    // These are logical camera coordinates, independent of the output video mode.
    const float width = 640.0f, height = 448.0f;
    float left, top;
    if (flags & SplitX) {
        if (primary) left = -width - (primary - 1) * width;
        else left = (secondary - 1) * width + 0.0f;
    } else {
        if (primary) left = -width * 0.5f - (primary - 1) * width;
        else left = (secondary - 1) * width + (-width * 0.5f);
    }
    float right = left + width;
    if (flags & SplitY) {
        if (rear) top = (rear - 1) * height + height;
        else top = 0.0f - (front - 1) * height;
    } else {
        if (rear) top = (rear - 1) * height + height * 0.5f;
        else top = height * 0.5f - (front - 1) * height;
    }
    viewport[0] = left;
    viewport[1] = right;
    viewport[2] = top;
    viewport[3] = top - height;
}

int ShotBank::primaryRear() {
    return primary == 1 && rear == 1;
}

int ShotBank::secondaryRear() {
    return secondary == 1 && rear == 1;
}

int ShotBank::primaryFront() {
    return primary == 1 && front == 1;
}

int ShotBank::secondaryFront() {
    return secondary == 1 && front == 1;
}

int secondaryFrontActive(ShotBank *bank) {
    return bank->secondary == 1 && bank->front == 1;
}

void ShotBank::setLayout(const ViewLayout *layout) {
    int horizontal = layout->horizontal;
    unsigned column = layout->column;
    int vertical = layout->vertical;
    unsigned row = layout->row;
    unsigned options = layout->flags;
    switch (horizontal) {
    case 1: primary = column; secondary = 0; break;
    case 2: secondary = column; primary = 0; break;
    case 0:
    default: secondary = primary = 1; break;
    }
    switch (vertical) {
    case 1: rear = row; front = 0; break;
    case 2: front = row; rear = 0; break;
    case 0:
    default: front = rear = 1; break;
    }
    if (options & NarrowAngle) {
        for (int i = 0; i < 4; ++i) channels[i].onboardAngle = 45.0f;
    }
    flags = options;
    if ((options & LayoutMask) == RotateViews) fullWidthViewport();
    else computeViewport();
}

// Puts every camera of the four channels back at its start, for a race or for none.
void ShotBank::reset(ShotRace *race, int car) {
    CameraOptions *options = cameraOptions();
    int i;

    seedRandom(&seed, shotRandomSeed());
    viewport[0] = -320.0f;
    viewport[1] = 320.0f;
    viewport[2] = 224.0f;
    viewport[3] = -224.0f;
    viewport[4] = 0.1f;
    viewport[5] = 750.0f;
    viewport[6] = 320.0f;
    primary = 1;
    secondary = 1;
    rear = 1;
    front = 1;
    flags = 0;
    viewWeight = 0.2f;
    frameCounter = 0;
    for (i = 0; i < 4; ++i) controlled[i] = 1;
    demoActive = 0;
    cue = 1;
    cueTime = 4.0f;
    resetGrooveMeter(grooveMeter);
    reinterpret_cast<CameraDirectorState *>(this)->reset();
    current = 0;
    previous = 1;
    resetCameraLaps(reinterpret_cast<CameraLapHistory *>(viewState),
                    reinterpret_cast<CameraSession *>(race));

    for (i = 0; i < 4; ++i) {
        ShotState *selection = &channels[i].selection;
        SlotFlags *slots = reinterpret_cast<SlotFlags *>(&channels[i]);
        int preset = options->preset;
        ranges[i].view = ShotRange::CourseView;
        if (preset < 0 || preset >= 4) preset = 0;
        int mode = options->modes[preset];
        signed char *slot = reinterpret_cast<signed char *>(cameraSlot(preset));
        int valid = (slot[0] >> preset) & 1;
        if (!valid) mode = slot[2];
        ranges[i].first = preset;
        ranges[i].last = mode;
        if (race && i == 0) {
            int resultOption = race->resultOption;
            if (playsDemo(race->race) && !resultOption) {
                int category, variant;
                pdistd::nextRandom(&seed);
                chooseDemo(&category, &variant, pdistd::randFloat01(&seed));
                ranges[0].first = category;
                ranges[0].last = variant;
                weight = 0.0f;
            }
        }
        channels[i].state = 0;
        channels[i].view = &channels[i].designer;
        reinterpret_cast<ShotChannelHeader *>(&channels[i])->watcher.reset();
        resetShotState(&channels[i].selection, race, car);
        reinterpret_cast<CameraBattleFocus *>(channels[i].pad)->reset(
            reinterpret_cast<RaceBattleContext *>(race), car, ranges[i].end());
        ShotView *onboard = &channels[i].onboard;
        onboard->configure(selection);
        DesignerCamera *designer = &channels[i].designer;
        designer->start(selection, -1, 0, 0, -1);
        FollowShotView *first = &channels[i].first;
        first->start(selection, 0);
        FollowShotView *second = &channels[i].second;
        second->start(selection, 0);
        CourseShotView *automatic = &channels[i].automatic;
        automatic->configure(selection);
        TimedShotView *roadside = &channels[i].roadside;
        roadside->configure(selection);
        TimedShotView *matrix = &channels[i].matrix;
        matrix->configure(selection);
        LapShotView *logger = &channels[i].logger;
        logger->configure(selection);
        ShotView *third = &channels[i].third;
        third->configure(selection);
        TimedShotView *orbit = &channels[i].orbit;
        orbit->configure(selection);

        if (race) {
            RaceCourse *course = race->course;
            ShotView *onboard = &channels[i].onboard;
            onboard->configure(selection);
            if (!race->race->v06()) {
                int shot = -1;
                switch (i) {
                case 0: shot = cameraOptions()->onboardShots[0]; break;
                case 1: shot = cameraOptions()->onboardShots[1]; break;
                }
                if (shot >= 0)
                    reinterpret_cast<CameraSelector *>(&channels[i].onboard)->selectPair(shot);
            }
            CourseCameraTable *cameras = course->data->cameras;
            DesignerCamera *designer = &channels[i].designer;
            designer->start(selection, -1, course, cameras->entries + cameras->count - 1, 0);
            FollowShotView *first = &channels[i].first;
            first->start(selection, course);
            FollowShotView *second = &channels[i].second;
            second->start(selection, course);
            CourseShotView *automatic = &channels[i].automatic;
            automatic->start(selection, course, 0.0f);
            TimedShotView *roadside = &channels[i].roadside;
            roadside->configure(selection);
            TimedShotView *matrix = &channels[i].matrix;
            matrix->start(selection, 10.0f);
            LapShotView *logger = &channels[i].logger;
            logger->startLap(selection, -1, 0);
            ShotView *third = &channels[i].third;
            third->configure(selection);
            TimedShotView *orbit = &channels[i].orbit;
            orbit->start(selection, 0.0f);
            resetTrack(reinterpret_cast<CameraTrack *>(origin), course->data->extension);
        }
        slots->reset();
        slots->setSlot0(selection->first, -1);
        slots->setSlot2(static_cast<signed char>(channels[i].view->header[0]));
        slots->setSlot3(ranges[i].start());
    }
}

void ShotBank::setPrevious(int index) {
    previous = index;
}

void ShotBank::setCurrent(int index) {
    current = index;
}

void ShotBank::bounds(const ShotBounds *source, float *out) {
    out[2] = source->x;
    out[3] = source->y;
    out[4] = source->z;
    out[5] = source->radius;
    out[0] = origin[0];
    out[1] = origin[1];
    if (overrideOrigin) {
        out[0] = customOrigin[0];
        out[1] = customOrigin[1];
    }
    if (overrideBounds) {
        out[2] = customBounds[0];
        out[3] = customBounds[1];
        out[4] = customBounds[2];
        out[5] = customBounds[3];
    }
}

void updateRaceCameras(void *cameras, RaceOrganization *organization, void *dynamics) {
    enum { PreviousPreset = 0x800000, NextPreset = 0x1000000, PresetCount = 4 };
    ShotBank *bank = static_cast<ShotBank *>(cameras);
    ShotRace *race = reinterpret_cast<ShotRace *>(organization);
    int starting, changed;
    int skipping = race->skipping;
    starting = race->startDelay > 0;
    changed = 0;
    int locked = 0;
    if (bank->previous >= 2)
        locked = reinterpret_cast<SplitViewOptions *>(cameraOptions())->lockViews != 0;
    CANCEL_BLEND(bank);
    bank->blend = 0.5f;
    if (bank->demoActive) {
        advanceDemo(bank, race, dynamics);
        return;
    }
    bank->updateCueTime(race);
    CameraLapHistory *laps = reinterpret_cast<CameraLapHistory *>(bank->viewState);
    advanceCameraLaps(laps, reinterpret_cast<CameraSession *>(race));
    for (int i = 0; i < bank->previous; ++i) {
        ShotChannel *channel = &bank->channels[i];
        CameraPad *pad = reinterpret_cast<CameraPad *>(bank->channels[i].state);
        ShotState *shot = &channel->selection;
        CameraBattleWatcher *watcher = reinterpret_cast<CameraBattleWatcher *>(channel->header + 32);
        CameraBattleFocus *focus = reinterpret_cast<CameraBattleFocus *>(shot + 1);
        int mode;
        unsigned buttons;
        readCameraPad(pad, mode, buttons);
        if (locked) {
            bank->ranges[i].first = 0;
            bank->ranges[i].last = 0;
        }
        if (skipping) {
            bank->ranges[i].first = 5;
            bank->ranges[i].last = 0;
            mode = 1;
        }
        shot->flags = bank->ranges[i].start();
        shot->phase = bank->ranges[i].end();
        reinterpret_cast<SlotFlags *>(channel)->clearFlags();
        if (!starting) {
            RaceBattleContext *battle = reinterpret_cast<RaceBattleContext *>(race);
            watcher->update(battle, static_cast<CameraBattleDirector *>(dynamics), bank->channels[i].view->inTransition() ^ 1);
            focus->update(battle, shot, watcher, bank->ranges[i].end());
        }
        evaluateShot(shot, 1);
        switch (mode) {
        case 0:
            changed = updateGridShot(bank, race, (int)dynamics, pad->asControl(), i);
            if (i == 0) {
                CameraOptions *options = cameraOptions();
                ShotView *onboard = &bank->channels[0].onboard;
                options->onboardShots[0] = onboard->selectedIndex();
            }
            if (i == 1) {
                CameraOptions *options = cameraOptions();
                ShotView *onboard = &bank->channels[1].onboard;
                options->onboardShots[1] = onboard->selectedIndex();
            }
            break;
        case 1:
        case 2:
        case 3:
            if (skipping) {
                changed = updateFollowShot(bank, race, (int)dynamics, pad->asControl(), i);
                break;
            }
            if (!locked) {
                int preset = bank->ranges[i].start();
                int old = preset;
                if (buttons & PreviousPreset) {
                    if (--preset < 0) preset = PresetCount - 1;
                }
                if (buttons & NextPreset) {
                    if (++preset >= PresetCount) preset = 0;
                }
                if (preset != old) {
                    setShotControls(bank, (int)race, i, preset, cameraOptions()->modes[preset]);
                    int mix = 0;
                    if (preset == 1) mix = bank->weight < 0.5f ? 1 : 2;
                    RaceEventQueue &events = reinterpret_cast<ShotRaceEvents *>(race)->queue;
                    events.post(RaceEventQueue::TestMessage - 2, (mix << 16) | (preset << 8) | i, 0);
                }
            }
            switch (bank->ranges[i].start()) {
            case 1: changed = bank->updateMusicShot(race, (int)dynamics, pad->asControl(), i); break;
            case 2: changed = updateAutomaticShot(bank, race, (int)dynamics, pad->asControl(), i); break;
            case 0:
            default: changed = updateCarShot(bank, race, (int)dynamics, pad->asControl(), i); break;
            }
            break;
        }
        CourseShotView *view = static_cast<CourseShotView *>(bank->channels[i].view);
        stepVariableCamera(view, race, pad, shot, laps);
        if (view->resolvedMode()) CANCEL_BLEND(bank);
        if (changed) view->tracking = 0;
        reinterpret_cast<ShotTransition *>(shot)->save();
    }
    ++bank->frameCounter;
    bank->updateCues(race);
}

extern "C" {

void setupOverlayProjection() {
    pglTexParameter(0, 1);
    pglEnable(6);
    pglDisable(5);
    pglDisable(100);
    pglDisable(3);
    pglDisable(15);
    pglDisable(16);
    pglDisable(13);
    pglDisable(14);
    pglMatrixMode(1);
    pglLoadIdentity();
    pglOrtho(0.0f, 640.0f, 448.0f, 0.0f, -1.0f, 1.0f);
    pglMatrixMode(0);
    pglLoadIdentity();
}

}

int ShotBank::targets(int target) {
    ShotState *channel = &channels[current].selection;
    int result = 0;
    if (channel->mode == 0)
        result = target == (int)channel->targets[0];
    return result;
}

int ShotBank::viewMode() {
    return channels[current].view->mode();
}

int ShotBank::viewStatus() {
    return channels[current].view->status();
}

int ShotBank::needsIndexChange(ShotRace *race, int index) {
    int change = 1;
    if (viewMode() == 0) {
        int first = channels[current].selection.first;
        change = first != index;
    }
    ShotView *view = channels[current].view;
    if (view == &channels[current].onboard && onboardTracksCar(view, race, race->grid->cars[index]))
        change = 0;
    return change;
}

int ShotBank::needsTargetChange(ShotRace *race, CameraTarget *target) {
    int change = 1;
    if (viewMode() == 0)
        change = channels[current].selection.targets[0] != target;
    ShotView *view = channels[current].view;
    if (view == &channels[current].onboard && onboardTracksCar(view, race, target))
        change = 0;
    return change;
}

int ShotBank::viewGroup() {
    int group = 2;
    switch (channels[current].view->mode()) {
    case 0:
    case 1: group = 0; break;
    case 2: group = 1; break;
    case 3: break;
    }
    return group;
}

float cameraDirectorClampedBlend(unsigned int param_0) {
    float val_1;

    val_1 = *(float *)(unsigned char *)(param_0 + 608);
    if (val_1 < 0.0f) {
        val_1 = 0.0f;
    }
    if (1.0f < val_1) {
        val_1 = 1.0f;
    }
    return val_1;
}

void ShotBank::applyViewOffset() {
    float offset;
    switch (flags & EyeMask) {
    case 1: offset = viewWeight * 0.5f; break;
    case 2: offset = -viewWeight * 0.5f; break;
    case 0:
    default: offset = 0.0f; break;
    }
    translateModel(offset, 0.0f, 0.0f);
    if ((flags & LayoutMask) == RotateViews) {
        float angle = 60.0f;
        if (flags & NarrowAngle) angle = 45.0f;
        if (primary >= 2) gt2k_menu::setCameraParamFloat(-((primary - 1) * angle));
        if (secondary >= 2) gt2k_menu::setCameraParamFloat((secondary - 1) * angle);
    }
    channels[current].view->update();
}

int ShotBank::selectSecond(int index) {
    channels[index].view = &channels[index].second;
    return 0;
}

int ShotBank::selectFirst(int index) {
    channels[index].view = &channels[index].first;
    return 0;
}

int ShotBank::selectThird(int index) {
    channels[index].view = &channels[index].third;
    return 0;
}

int ShotBank::selectOnboard(int index, int, int, int configure) {
    if (configure) {
        ShotChannel *channel = &channels[index];
        ShotView *view = &channel->onboard;
        view->configure(&channel->selection);
    }
    channels[index].view = &channels[index].onboard;
    return 0;
}

void choosePairShot(ShotBank *bank, ShotRace *race, int index, CameraSelector *selector) {
    int candidates[16];
    int choice = 0;
    int count = selector->pairChoices(race, index, candidates, 16, 9, 2);
    if (count >= 2) {
        pdistd::nextRandom(&bank->seed);
        choice = (int)(count * pdistd::randFloat01(&bank->seed)) % count;
        if (choice >= count) choice = 0;
        else choice = candidates[choice];
    }
    selector->select(choice);
}

void chooseCarShot(ShotBank *bank, int car, CameraSelector *selector) {
    int candidates[16];
    int choice = 0;
    int count = selector->choices(car, candidates, 16, 1, 2);
    if (count >= 2) {
        pdistd::nextRandom(&bank->seed);
        choice = (int)(count * pdistd::randFloat01(&bank->seed)) % count;
        if (choice >= count) choice = 0;
        else choice = candidates[choice];
    }
    selector->select(choice);
}

extern "C" {

int shotCarHasStatus3(ShotBank *, ShotLink *shot) {
    return mapCarStatus(shot->car) == 3;
}

}

ShotLink *nextShotCar(ShotBank *bank, ShotList *list, ShotLink *start) {
    ShotLink *shot = start;
    int count = list->count;
    for (int i = 0; i < count; ++i) {
        shot = shot->next;
        if (!shot) shot = list->first;
        if (shot && shotCarHasStatus3(bank, shot)) return shot;
    }
    return start;
}

ShotLink *previousShotCar(ShotBank *bank, ShotList *list, ShotLink *start) {
    ShotLink *shot = start;
    int count = list->count;
    for (int i = 0; i < count; ++i) {
        shot = shot->previous;
        if (!shot) shot = list->last;
        if (shot && shotCarHasStatus3(bank, shot)) return shot;
    }
    return start;
}

int nextShotIndex(ShotBank *bank, ShotRace *race, int start) {
    int count = race->grid->count;
    int limit = count;
    for (int i = 0; i < limit; ++i) {
        int index = (start + i) % count;
        if (shotCarHasStatus3(bank, race->grid->cars[index])) return index;
    }
    return start;
}

int previousShotIndex(ShotBank *bank, ShotRace *race, int start) {
    int count = race->grid->count;
    int limit = count;
    for (int i = 0; i < limit; ++i) {
        int index = (start + count - i) % count;
        if (shotCarHasStatus3(bank, race->grid->cars[index])) return index;
    }
    return start;
}

ee_u64 cameraDirectorSlotMode(unsigned int param_0, unsigned int param_1) {
    return (short)*(unsigned short *)(unsigned char *)(param_1 * 0x24c0 + param_0 + 1192);
}

ShotChannel *ShotBank::active() {
    return &channels[current];
}

void setCameraDirectorSlotFadeB(unsigned int param_0, float param_1) {
    *(float *)(unsigned char *)(param_0 + 24) = param_1;
    return;
}

void setCameraDirectorSlotFadeA(unsigned int param_0, float param_1) {
    *(float *)(unsigned char *)(param_0 + 20) = param_1;
    return;
}

ee_u64 cameraDirectorActiveMatrixPtr(unsigned int param_0) {
    struct CameraDirectorSlotHeader *val_1;

    val_1 = (struct CameraDirectorSlotHeader *)param_0;
    return (int)(*(unsigned int *)(unsigned char *)(val_1->activeSlot * 0x24c0 + (unsigned int)val_1 + 1492) + 64);
}

float ShotBank::vectorZ(int index) {
    ShotVector *vector = &channels[current].view->vectors[index];
    return vector->z;
}

float ShotBank::vectorY(int index) {
    ShotVector *vector = &channels[current].view->vectors[index];
    return vector->y;
}

float ShotBank::vectorX(int index) {
    ShotVector *vector = &channels[current].view->vectors[index];
    return vector->x;
}

void ShotBank::transformZ() {
    channels[current].view->transformZ();
}

void ShotBank::transformY() {
    channels[current].view->transformY();
}

void ShotBank::transformX() {
    channels[current].view->transformX();
}

ee_u64 cameraDirectorActiveCarIndex(unsigned int param_0) {
    struct CameraDirectorSlotHeader *val_1;

    val_1 = (struct CameraDirectorSlotHeader *)param_0;
    return (int)*(unsigned int *)(unsigned char *)(val_1->activeSlot * 0x24c0 + (unsigned int)val_1 + 1208);
}

float ShotBank::lens() {
    return channels[current].view->lens;
}

void ShotBank::applyLens() {
    channels[current].view->applyLens();
}

ee_u64 cameraDirectorActiveUpdated(unsigned int param_0) {
    struct CameraDirectorSlotHeader *val_1;

    val_1 = (struct CameraDirectorSlotHeader *)param_0;
    return (int)*(unsigned int *)(*(unsigned char **)(unsigned char *)(val_1->activeSlot * 0x24c0 + (unsigned int)val_1 + 1492) + 216);
}

void ShotBank::setViewport() {
    channels[current].view->setViewport(viewport);
}

void ShotBank::refresh() {
    channels[current].view->refresh();
}

float ShotBank::scale() {
    return channels[current].view->scale;
}

ee_u64 cameraDirectorActiveSlotMode(unsigned int param_0) {
    struct CameraDirectorSlotHeader *val_1;

    val_1 = (struct CameraDirectorSlotHeader *)param_0;
    return (short)*(unsigned short *)(unsigned char *)(val_1->activeSlot * 0x24c0 + (unsigned int)val_1 + 1192);
}

extern "C" {

int initializeCurrentShot(ShotBank *bank, int index) {
    return initializeShotView(&bank->channels[bank->current].selection, index, 0);
}

}

float ShotBank::getWeight() {
    return viewWeight;
}

void ShotBank::setWeight(float value) {
    viewWeight = value;
}

ee_u64 cameraDirectorModeBits(unsigned int param_0) {
    return (ee_u64)*(unsigned int *)(unsigned char *)(param_0 + 0x9710) & 3;
}

ee_u64 cameraDirectorReplayTarget(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 0x9708);
}

ee_u64 cameraDirectorReplayState(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 0x970c);
}

ee_u64 cameraDirectorCoursePtr(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 0x9704);
}

ee_u64 cameraDirectorRacePtr(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 0x9700);
}

void ShotBank::setState(int index, int value) {
    channels[index].state = value;
}

ee_u64 cameraDirectorActiveSlot(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 0x96d8);
}

ee_u64 cameraDirectorSlotCount(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 0x96dc);
}

float cameraDirectorFadeRate(unsigned int param_0) {
    return *(float *)(unsigned char *)(param_0 + 620);
}

ee_u64 cameraDirectorFadeFlags(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 616);
}

void setCameraDirectorBlend(unsigned int param_0, float param_1) {
    *(float *)(unsigned char *)(param_0 + 608) = param_1;
    return;
}

ee_u64 cameraDirectorBlendMode(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 604);
}

int ShotBank::hasOverride() {
    return overrideOrigin || overrideBounds;
}

void setCameraDirectorViewFlags(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 628) = param_1;
    return;
}

void ShotBank::requestUpdate() {
    pending = 1;
}

int ShotBank::rangeEnd(int index) {
    return ranges[index].end();
}

int ShotBank::rangeStart(int index) {
    return ranges[index].start();
}

ee_u64 cameraDirectorSlotActiveCamera(unsigned int param_0, unsigned int param_1) {
    return (int)*(unsigned int *)(unsigned char *)(param_1 * 0x24c0 + param_0 + 1492);
}

void ShotBank::setView(int index, ShotView *view) {
    channels[index].view = view;
}

ee_u64 cameraDirectorSlotEnvmapPtr(unsigned int param_0, unsigned int param_1) {
    return (int)*(unsigned int *)(unsigned char *)(param_1 * 0x24c0 + param_0 + 0x2780);
}

ShotChannel *ShotBank::channel(int index) {
    return &channels[index];
}

ee_u64 cameraDirectorSlotStatePtr(unsigned int param_0, unsigned int param_1) {
    return (int)(param_1 * 0x24c0 + param_0 + 1396);
}

ee_u64 cameraDirectorSlotFrustumPtr(unsigned int param_0, unsigned int param_1) {
    return (int)(param_1 * 0x24c0 + param_0 + 800);
}

ee_u64 cameraDirectorSlotControlPtr(unsigned int param_0, unsigned int param_1) {
    return (int)(param_1 * 0x24c0 + param_0 + 1184);
}

ee_u64 cameraDirectorSlotZoomupPtr(unsigned int param_0, unsigned int param_1) {
    return (int)(param_1 * 0x24c0 + param_0 + 0x22c0);
}

ee_u64 cameraDirectorSlotMatrixPtr(unsigned int param_0, unsigned int param_1) {
    return (int)(param_1 * 0x24c0 + param_0 + 0x25c0);
}

ee_u64 cameraDirectorSlotHeliPtr(unsigned int param_0, unsigned int param_1) {
    return (int)(param_1 * 0x24c0 + param_0 + 0x2180);
}

ee_u64 cameraDirectorSlotLoggerPtr(unsigned int param_0, unsigned int param_1) {
    return (int)(param_1 * 0x24c0 + param_0 + 0x2440);
}

ee_u64 cameraDirectorSlotAutomountPtr(unsigned int param_0, unsigned int param_1) {
    return (int)(param_1 * 0x24c0 + param_0 + 0x2000);
}

ee_u64 cameraDirectorSlotAutomaticPtr(unsigned int param_0, unsigned int param_1) {
    return (int)(param_1 * 0x24c0 + param_0 + 0x1ec0);
}

ee_u64 cameraDirectorSlotStartingPtr(unsigned int param_0, unsigned int param_1) {
    return (int)(param_1 * 0x24c0 + param_0 + 0x1d80);
}

ee_u64 cameraDirectorSlotPasslinePtr(unsigned int param_0, unsigned int param_1) {
    return (int)(param_1 * 0x24c0 + param_0 + 0x1c40);
}

ee_u64 cameraDirectorSlotDesignerPtr(unsigned int param_0, unsigned int param_1) {
    return (int)(param_1 * 0x24c0 + param_0 + 1920);
}

ee_u64 cameraDirectorSlotOnBoardPtr(unsigned int param_0, unsigned int param_1) {
    return (int)(param_1 * 0x24c0 + param_0 + 1536);
}

__asm__(".comm __ti14RaceCameraBase,12,8\n"
        ".comm __ti13CameraManager,12,8");

extern "C" {
extern int __ti13CameraManager[3];
extern int __ti14RaceCameraBase[3];

void *__tf14RaceCameraBase(void);

void *__tf13CameraManager(void) {
    if (!__ti13CameraManager[0]) {
        __tf14RaceCameraBase();
        __rtti_si(__ti13CameraManager,
                  reinterpret_cast<const char *>(cameraDirectorDispatch + 90),
                  __ti14RaceCameraBase);
    }
    return __ti13CameraManager;
}

void *__tf14RaceCameraBase(void) {
    if (!__ti14RaceCameraBase[0]) {
        __tf10CameraBase();
        __rtti_si(__ti14RaceCameraBase,
                  reinterpret_cast<const char *>(cameraDirectorDispatch + 94),
                  __ti10CameraBase);
    }
    return __ti14RaceCameraBase;
}
}

extern "C" {
extern char cameraDirectorSlotRtti[] __asm__("__tf13CameraManager");
extern char cameraDirectorSlotRelease[] __asm__("releaseCameraDirector__FP21CameraDirectorStoragei");
extern char cameraDirectorSlotSetViewport[] __asm__("setViewport__8ShotBank");
extern char cameraDirectorSlotApplyViewOffset[] __asm__("applyViewOffset__8ShotBank");
extern char cameraDirectorSlotTransformX[] __asm__("transformX__8ShotBank");
extern char cameraDirectorSlotTransformY[] __asm__("transformY__8ShotBank");
extern char cameraDirectorSlotTransformZ[] __asm__("transformZ__8ShotBank");
extern char cameraDirectorSlotProjection[] __asm__("cameraBaseStoreProjectionMatrix");
extern char cameraDirectorSlotView[] __asm__("cameraBaseStoreViewMatrix");
extern char cameraDirectorSlotSetFadeA[] __asm__("setCameraDirectorSlotFadeA__FUif");
extern char cameraDirectorSlotSetFadeB[] __asm__("setCameraDirectorSlotFadeB__FUif");
extern char cameraDirectorSlotScale[] __asm__("scale__8ShotBank");
extern char cameraDirectorSlotApplyLens[] __asm__("applyLens__8ShotBank");
extern char cameraDirectorSlotNeedsIndexChange[] __asm__("needsIndexChange__8ShotBankP8ShotRacei");
extern char cameraDirectorSlotViewStatus[] __asm__("viewStatus__8ShotBank");
extern char cameraDirectorSlotViewGroup[] __asm__("viewGroup__8ShotBank");
extern char garageCarCellTypeInfo[] __asm__("__tiQ29gt2k_menut4Cell1Z9GarageCar");
extern char __ti14CarInformation[];

extern const void *const cameraDirectorDispatch[] __attribute__((aligned(8))) = {
    0, cameraDirectorSlotRtti,
    0, cameraDirectorSlotRelease,
    0, cameraDirectorSlotSetViewport,
    0, cameraDirectorSlotApplyViewOffset,
    0, cameraDirectorSlotTransformX,
    0, cameraDirectorSlotTransformY,
    0, cameraDirectorSlotTransformZ,
    0, cameraDirectorSlotProjection,
    0, cameraDirectorSlotView,
    0, cameraDirectorSlotSetFadeA,
    0, cameraDirectorSlotSetFadeB,
    0, cameraDirectorSlotScale,
    0, cameraDirectorSlotApplyLens,
    0, cameraDirectorSlotNeedsIndexChange,
    0, cameraDirectorSlotViewStatus,
    0, cameraDirectorSlotViewGroup,
    reinterpret_cast<const void *>(0x61473531),
    reinterpret_cast<const void *>(0x65676172),
    reinterpret_cast<const void *>(0x65656857),
    reinterpret_cast<const void *>(0x73694c6c),
    reinterpret_cast<const void *>(0x00000074),
    0,
    reinterpret_cast<const void *>(0x67393251),
    reinterpret_cast<const void *>(0x5f6b3274),
    reinterpret_cast<const void *>(0x756e656d),
    reinterpret_cast<const void *>(0x694c3474),
    reinterpret_cast<const void *>(0x5a317473),
    reinterpret_cast<const void *>(0x61473131),
    reinterpret_cast<const void *>(0x65676172),
    reinterpret_cast<const void *>(0x65656857),
    reinterpret_cast<const void *>(0x0000006c),
    0,
    reinterpret_cast<const void *>(0x61473131),
    reinterpret_cast<const void *>(0x65676172),
    reinterpret_cast<const void *>(0x65656857),
    reinterpret_cast<const void *>(0x0000006c),
    reinterpret_cast<const void *>(0x67393251),
    reinterpret_cast<const void *>(0x5f6b3274),
    reinterpret_cast<const void *>(0x756e656d),
    reinterpret_cast<const void *>(0x65433474),
    reinterpret_cast<const void *>(0x5a316c6c),
    reinterpret_cast<const void *>(0x61473131),
    reinterpret_cast<const void *>(0x65676172),
    reinterpret_cast<const void *>(0x65656857),
    reinterpret_cast<const void *>(0x0000006c),
    0,
    reinterpret_cast<const void *>(0x61473331),
    reinterpret_cast<const void *>(0x65676172),
    reinterpret_cast<const void *>(0x4c726143),
    reinterpret_cast<const void *>(0x00747369),
    reinterpret_cast<const void *>(0x67393251),
    reinterpret_cast<const void *>(0x5f6b3274),
    reinterpret_cast<const void *>(0x756e656d),
    reinterpret_cast<const void *>(0x694c3474),
    reinterpret_cast<const void *>(0x5a317473),
    reinterpret_cast<const void *>(0x72614739),
    reinterpret_cast<const void *>(0x43656761),
    reinterpret_cast<const void *>(0x00007261),
    reinterpret_cast<const void *>(0x72614739),
    reinterpret_cast<const void *>(0x43656761),
    reinterpret_cast<const void *>(0x00007261),
    0,
    garageCarCellTypeInfo,
    reinterpret_cast<const void *>(0x40000000),
    __ti14CarInformation,
    reinterpret_cast<const void *>(0x40000010),
    reinterpret_cast<const void *>(0x67393251),
    reinterpret_cast<const void *>(0x5f6b3274),
    reinterpret_cast<const void *>(0x756e656d),
    reinterpret_cast<const void *>(0x65433474),
    reinterpret_cast<const void *>(0x5a316c6c),
    reinterpret_cast<const void *>(0x72614739),
    reinterpret_cast<const void *>(0x43656761),
    reinterpret_cast<const void *>(0x00007261),
    reinterpret_cast<const void *>(0x61433331),
    reinterpret_cast<const void *>(0x6172656d),
    reinterpret_cast<const void *>(0x616e614d),
    reinterpret_cast<const void *>(0x00726567),
    reinterpret_cast<const void *>(0x61523431),
    reinterpret_cast<const void *>(0x61436563),
    reinterpret_cast<const void *>(0x6172656d),
    reinterpret_cast<const void *>(0x65736142),
    0,
    0,
    reinterpret_cast<const void *>(0x6e553974),
    reinterpret_cast<const void *>(0x72417469),
    reinterpret_cast<const void *>(0x31616e65),
    reinterpret_cast<const void *>(0x34366955),
    0,
    0,
};
}
