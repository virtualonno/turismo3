#include "core/camera/shot_bank.h"
#include "core/camera/shot_transition.h"
#include "core/camera/shot_race_events.h"
#include "core/system/video_mode.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include <new>

struct CameraRaceContext;
struct CameraTrackPosition;
struct DesignerCameraState;
struct ReplayCameraArg;
struct ShotTransition;
CourseCamera *findShotCamera(CameraRaceContext *race, CameraTrackPosition *position, int full);
void startDesignerCamera(DesignerCameraState *camera, ReplayCameraArg *state);
extern "C" void stepVariableCamera(void *camera, void *race, void *control, void *state, void *viewState);

static inline CourseCamera *cameraAt(ShotRace *race, ShotState *state, int full) {
    return findShotCamera(reinterpret_cast<CameraRaceContext *>(race),
                          reinterpret_cast<CameraTrackPosition *>(state), full);
}

static inline void startFallback(DesignerCamera *camera, ShotState *state) {
    startDesignerCamera(reinterpret_cast<DesignerCameraState *>(camera),
                        reinterpret_cast<ReplayCameraArg *>(state));
}

struct CameraBlendSource;

void setShotBlend(ShotBank *bank, CameraBlendSource *source);

static inline void blendFrom(ShotBank *bank, DesignerCamera *camera) {
    setShotBlend(bank, reinterpret_cast<CameraBlendSource *>(camera));
}

void setShotBlend(ShotBank *bank, CameraBlendSource *source) {
    float amount = reinterpret_cast<DesignerCamera *>(source)->weight();
    if (amount > 4.0f) amount = 4.0f;
    if (amount > 0.0f) {
        bank->mode = ShotBank::BlendViews;
        bank->blend = amount;
    }
}

// Decides whether the view of a channel has run its course.
int ShotBank::needsViewChange(int index, ShotRace *race, int cueOnly) {
    int cued = cue > 0;
    float time = cueTime;
    int reason = channels[index].view->changeReason(race, ranges[index].start());
    int change;
    if (race->skipping) {
        change = channels[index].view->finished() != 0;
    } else if (cueOnly) {
        change = 0;
        if (reason != 1) {
            if (reason == 2) change = 1;
        } else if (time < 1.3f) {
            if (!cued) reason = 0;
            change = reason;
        } else {
            change = 1;
        }
    } else {
        if (reason == 2 || !(time < 1.3f)) change = 1;
        else change = cued;
    }
    return change;
}

// Shows the course camera covering the car, else one from another lap, else a free designer view.
// Shows the course camera covering the car, else one from another lap, else a free designer view.
int ShotBank::selectCourseCamera(int index, ShotRace *race, Control *control, int flags) {
    ShotChannel *channel = &channels[index];
    DesignerCamera *camera = &channel->designer;
    ShotState *state = &channel->selection;
    RaceCourse *course = race->course;
    int changed = (flags & TargetChanged) != 0;
    int full = state->elapsed;
    int replace = flags & ReplaceShot;
    CourseCamera *current = camera->shot;
    int fallback = 0;
    channels[index].view = camera;
    if (race->skipping) {
        full = 1;
        if (pending) {
            pending = 0;
            replace = 1;
        }
    }
    if (!current) {
        CourseCamera *shot = cameraAt(race, state, 1);
        if (shot) {
            channels[index].view = camera;
            camera->start(state, -1, course, shot, shot - course->data->cameras->entries);
            return 1;
        }
        int lap;
        shot = findNextLapCamera(race, state, &lap);
        if (shot) {
            channels[index].view = camera;
            camera->start(state, lap, course, shot, shot - course->data->cameras->entries);
            postTestMessage(race, "TEST : starting camera : set OTHER forcibly !!!!");
            return 1;
        }
        selectOnboard(index, reinterpret_cast<int>(race), reinterpret_cast<int>(control), 1);
        return 1;
    }
    if (!replace) {
        if (camera->outside(race, state)) changed = 1;
        fallback = static_cast<signed char>(camera->header[0]) == 0;
        if (changed) {
            resetShotTime(reinterpret_cast<ShotTransition *>(state));
            channels[index].view = camera;
            camera->start(state, camera->lap, course, current, current - course->data->cameras->entries);
            stepVariableCamera(camera, race, control, state, viewState);
            if (camera->finished()) {
                CourseCamera *shot = cameraAt(race, state, 1);
                if (shot) {
                    channels[index].view = camera;
                    camera->start(state, -1, course, shot, shot - course->data->cameras->entries);
                    return 1;
                }
                startFallback(camera, state);
                return 1;
            }
        }
        if (!needsViewChange(index, race, 1)) return changed;
    }
    CourseCamera *shot = cameraAt(race, state, full);
    int cut = 0;
    if (full) cut = 1;
    if (replace) cut = 1;
    if (shot != current) cut = 1;
    if (shot && cut) {
        if (flags) blendFrom(this, camera);
        channels[index].view = camera;
        camera->start(state, -1, course, shot, shot - course->data->cameras->entries);
        return 1;
    }
    int lap;
    shot = findNextLapCamera(race, state, &lap);
    if (!shot || shot == current) {
        if (flags && !fallback) blendFrom(this, camera);
        startFallback(camera, state);
        camera->phase = 2;
        camera->phaseFrames = 3 * VideoFrameRate;
        return 1;
    }
    if (flags) blendFrom(this, camera);
    channels[index].view = camera;
    camera->start(state, lap, course, shot, shot - course->data->cameras->entries);
    camera->phase = 2;
    camera->phaseFrames = 3 * VideoFrameRate;
    postTestMessage(race, "TEST : set OTHER forcibly !!!!!!!!!");
    return 1;
}
