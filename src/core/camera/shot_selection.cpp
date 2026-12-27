#include "core/camera/shot_bank.h"
#include "core/camera/shot_car.h"
#include "core/camera/shot_channel.h"
#include "core/camera/shot_race_events.h"
#include "core/camera/shot_transition.h"
#include "core/race/car_physics.h"
#include "core/race/race_volume.h"
#include "core/system/control.h"
#include "core/system/pdistd_random.h"
#include "gt3/edition_manifest.h"
#include "core/system/video_mode.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"

// Red, blue, cyan, dark grey and white.
static float shotTints[5][3] = {
    { 1.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 1.0f },
    { 0.0f, 1.0f, 1.0f },
    { 0.3f, 0.3f, 0.3f },
    { 1.0f, 1.0f, 1.0f },
};

float nearShotLimits[5] = { 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
float normalShotLimits[5] = { 0.35f, 0.6f, 0.7f, 0.85f, 1.0f };
float farShotLimits[5] = { 0.0f, 0.3f, 0.5f, 0.7f, 1.0f };
int shotDistanceBand(int near, float scale, float distance) {
    float *limits = normalShotLimits;
    if (scale >= 3.0f) limits = farShotLimits;
    if (near) limits = nearShotLimits;
    for (int i = 0; i < 5; ++i)
        if (distance < limits[i]) return i;
    return 4;
}

struct DesignerCameraState;
struct LoopIntervals;
struct ReplayCameraArg;
struct ShotPairState;

namespace gt2k_game { struct GameStatus; GameStatus *getGameStatus(); }
extern float engineVolume;

int nextShotIndex(ShotBank *bank, ShotRace *race, int start);
int initializeDualShot(ShotPairState *view, int first, int second, int frames);
CourseCamera *findDistinctCamera(ShotRace *race, LoopIntervals *progress, int car, float seconds,
                                 CourseCamera *current, int *outLap);
void startDesignerCamera(DesignerCameraState *camera, ReplayCameraArg *state);
int onboardShotCount(DesignerCamera *camera) __asm__("onBoardCameraShotCount__FUi");

// The Japanese event list is one shorter.
enum { musicStyleEvent = GT3_RACE_MUSIC_STYLE_EVENT };

// Buttons that set the levels of a music replay.
enum { MusicUp = 0x40000, MusicDown = 0x80000, EffectsUp = 0x100000, EffectsDown = 0x200000 };

// Cuts between cars and cameras in time with the music, with a new set of effects for each cut.
int ShotBank::updateMusicShot(ShotRace *race, int, Control *control, int index) {
    int cut = 0;
    int retargeted = 0;
    int chosen = -1;
    unsigned pressed = 0;
    float blendBias = 0.0f;
    float projectionBias = 0.0f;
    int controlled = this->controlled[index] != 0;
    int starting = race->startDelay > 0;
    this->controlled[index] = 0;
    if (control) pressed = control->pressed();

    if (changeTarget) {
        float volume = effectsLevel;
        if (nextTarget) volume = 1.0f;
        engineVolume = volume;
    }

    RaceVolumeOptions *options = reinterpret_cast<RaceVolumeOptions *>(
        reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x2ff38);
    switch (pressed & (EffectsUp | EffectsDown)) {
    case EffectsDown:
        effectsLevel -= 0.1f;
        if (effectsLevel < 0.0f) effectsLevel = 0.0f;
        if (!nextTarget) engineVolume = effectsLevel;
        options->levels.effects = effectsLevel;
        break;
    case EffectsUp:
        effectsLevel += 0.1f;
        if (effectsLevel > 1.0f) effectsLevel = 1.0f;
        if (!nextTarget) engineVolume = effectsLevel;
        options->levels.effects = effectsLevel;
        break;
    }

    float previousWeight = weight;
    switch (pressed & (MusicUp | MusicDown)) {
    case MusicDown:
        weight -= 1.1f;
        if (weight < 0.0f) weight = 0.0f;
        options->levels.music = weight;
        break;
    case MusicUp:
        weight += 1.1f;
        if (weight > 1.0f) weight = 1.0f;
        options->levels.music = weight;
        break;
    }
    if (weight != previousWeight) {
        int style = weight < 0.5f ? 1 : 2;
        int target = index | 0x100;
        reinterpret_cast<ShotRaceEvents *>(race)->queue.post(musicStyleEvent, (style << 16) | target, 0);
    }

    int requested = 0;
    if (pressed & 0x2000000) requested = 1;
    if (pressed & 0x4000000) requested = 1;
    if (pressed & 0x8000000) requested = 1;
    if (pressed & 0x10000000) requested = 1;

    if (projectionActive && projectionFading) {
        projectionLevel -= 0.02f * 60.0f / VideoFrameRate;
        if (projectionLevel < 0.0f) projectionFading = 0;
    }

    ShotChannel *channel = &channels[index];
    ShotState *selection = &channel->selection;
    CameraBattleWatcher *watcher = &reinterpret_cast<ShotChannelHeader *>(channel)->watcher;
    int car = selection->first;
    if (watcher->slots[car].hasChanged()) {
        int rival = watcher->slots[car].getActiveTarget();
        if (rival >= 0 && !shotCarHasStatus3(this, race->grid->cars[rival])) rival = -1;
        if (rival < 0) {
            initializeShotView(selection, car, 2 * VideoFrameRate);
        } else {
            initializeDualShot(reinterpret_cast<ShotPairState *>(selection), car, rival, 2 * VideoFrameRate);
        }
        refreshShot(reinterpret_cast<ShotTransition *>(selection));
    }

    int beat = cue;
    if (starting) beat = 0;
    if (beat > 0 || controlled || requested) {
        float seconds = cueTime;
        int count = race->grid->count;
        unsigned *random = &seed;
        DesignerCamera *designer = &channels[index].designer;
        RaceCourse *course = race->course;
        int previous = selection->first;
        if (beat == 3) blendBias = -0.3f;
        pdistd::nextRandom(random);
        int next = (int)(pdistd::randFloat01(random) * count);
        if (next == previous) ++next;
        if (next >= count) next = 0;
        next = nextShotIndex(this, race, next);
        int rival = watcher->slots[next].getActiveTarget();
        if (rival >= 0 && !shotCarHasStatus3(this, race->grid->cars[rival])) rival = -1;
        if (rival < 0 || beat == 1) {
            initializeShotView(selection, next, 1);
        } else {
            initializeDualShot(reinterpret_cast<ShotPairState *>(selection), next, rival, 1);
        }
        refreshShot(reinterpret_cast<ShotTransition *>(selection));
        retargeted = next != previous;
        chosen = next;

        CourseCamera *shot = 0;
        int lap;
        for (int i = 0; i < count; ++i) {
            DesignerCamera *current = &channels[index].designer;
            shot = findDistinctCamera(race, reinterpret_cast<LoopIntervals *>(viewState), next,
                                      seconds, current->shot, &lap);
            if (shot) break;
            ++next;
            if (next >= count) next = 0;
            next = nextShotIndex(this, race, next);
            int rival = watcher->slots[next].getActiveTarget();
            if (rival >= 0 && !shotCarHasStatus3(this, race->grid->cars[rival])) rival = -1;
            if (rival < 0) {
                initializeShotView(selection, next, 1);
            } else {
                initializeDualShot(reinterpret_cast<ShotPairState *>(selection), next, rival, 1);
            }
            refreshShot(reinterpret_cast<ShotTransition *>(selection));
            retargeted = next != previous;
            if (retargeted) chosen = next;
        }

        if (shot) {
            cut = 1;
            channels[index].view = designer;
            designer->start(selection, lap, course, shot, shot - course->data->cameras->entries);
            designer->phase = 2;
            designer->phaseFrames = 10 * VideoFrameRate;
            pdistd::nextRandom(random);
            designer->roll = pdistd::randFloat01(random) * 20.0f - 10.0f;
            pdistd::nextRandom(random);
            if (pdistd::randFloat01(random) < 0.17f) {
                designer->zooming = 1;
                designer->zoomScale = 1.0f;
            }
            pdistd::nextRandom(random);
            if (pdistd::randFloat01(random) < 0.3f) {
                designer->leanOffset = pdistd::randFloat01(random) * 60.0f - 90.0f;
                designer->leaning = 1;
                designer->leanSpeed = 0.0f;
            }
            pdistd::nextRandom(random);
            if (pdistd::randFloat01(random) < 0.1f) {
                pdistd::nextRandom(random);
                float kick = pdistd::randFloat01(random) * 200.0f - 100.0f;
                designer->spring.reset(kick);
            }
        }

        pdistd::nextRandom(random);
        if (pdistd::randFloat01(random) < 0.25f || !shot) {
            cut = 1;
            pdistd::nextRandom(random);
            switch (shotDistanceBand(starting, seconds, pdistd::randFloat01(random))) {
            case 0: {
                CourseShotView *view = &channels[index].automatic;
                channels[index].view = view;
                view->start(selection, course, seconds);
                break;
            }
            case 1: {
                TimedShotView *view = &channels[index].roadside;
                channels[index].view = view;
                view->start(selection, seconds);
                break;
            }
            case 2: {
                TimedShotView *view = &channels[index].matrix;
                channels[index].view = view;
                view->start(selection, seconds);
                projectionBias = 0.5f;
                break;
            }
            case 3: {
                TimedShotView *view = &channels[index].orbit;
                channels[index].view = view;
                view->start(selection, seconds);
                break;
            }
            case 4:
            default: {
                int choice = 0;
                channels[index].view = designer;
                startDesignerCamera(reinterpret_cast<DesignerCameraState *>(designer),
                                    reinterpret_cast<ReplayCameraArg *>(selection));
                designer->phase = 2;
                designer->phaseFrames = 10 * VideoFrameRate;
                int choices = onboardShotCount(designer);
                int extra = choices - 3;
                if (extra > 0) {
                    pdistd::nextRandom(random);
                    choice = (int)(pdistd::randFloat01(random) * extra);
                    if (choice < 0) choice = 0;
                    if (choice >= extra) choice = extra - 1;
                    choice += 3;
                }
                reinterpret_cast<CameraSelector *>(designer)->select(choice);
                break;
            }
            }
        }

        pdistd::nextRandom(random);
        float chance = pdistd::randFloat01(random);
        overrideOrigin = 0;
        if (chance < 0.25f) {
            overrideOrigin = 1;
            pdistd::nextRandom(random);
            float near = pdistd::randFloat01(random) * 0.175f;
            if (near > 0.175f) near = 0.175f;
            pdistd::nextRandom(random);
            float far = pdistd::randFloat01(random) * 0.8f + 0.2f;
            if (chance < 0.0125f) {
                float swapped = near;
                near = far;
                far = swapped;
            }
            customOrigin[0] = near;
            customOrigin[1] = far;
        }

        projectionActive = 0;
        pdistd::nextRandom(random);
        if (pdistd::randFloat01(random) - projectionBias < 0.1f) {
            projectionActive = 1;
            pdistd::nextRandom(random);
            projectionLevel = (pdistd::randFloat01(random) * 150.0f + 50.0f) / 100.0f;
            projectionFading = 0;
            pdistd::nextRandom(random);
            if (pdistd::randFloat01(random) < 0.5f) projectionFading = 1;
        }

        pdistd::nextRandom(random);
        if (pdistd::randFloat01(random) - blendBias < 0.4f) mode = ShotBank::BlendViews;

        pdistd::nextRandom(random);
        float draw = pdistd::randFloat01(random);
        if (overrideBounds) {
            overrideBounds = 0;
            if (draw < 0.8f) overrideBounds = 1;
        } else if (draw < 0.1f) {
            overrideBounds = 1;
            pdistd::nextRandom(random);
            draw = pdistd::randFloat01(random);
            customBounds[3] = 0.0f;
            if (draw < 0.7f) {
                customBounds[3] = 1.0f;
            } else if (draw < 0.85f) {
                pdistd::nextRandom(random);
                customBounds[3] = pdistd::randFloat01(random);
            }
            pdistd::nextRandom(random);
            int tint = (int)(pdistd::randFloat01(random) * 5.0f) % 5;
            customBounds[0] = shotTints[tint][0];
            customBounds[1] = shotTints[tint][1];
            customBounds[2] = shotTints[tint][2];
        } else {
            overrideBounds = 0;
        }
    }

    if (cut) resetShotTime(reinterpret_cast<ShotTransition *>(selection));
    SlotFlags *slots = reinterpret_cast<SlotFlags *>(&channels[index]);
    if (retargeted) slots->setSlot0(chosen, -1);
    if (cut) slots->setSlot2(static_cast<signed char>(channels[index].view->header[0]));
    if (controlled) slots->setSlot3(ranges[index].start());
    return cut;
}
