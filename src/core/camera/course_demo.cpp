#include "core/camera/camera_director.h"
#include "core/camera/shot_bank.h"
#include "core/system/video_mode.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include <new>

extern "C" void stepVariableCamera(void *camera, void *race, void *control, void *state, void *viewState);

// Tours the cameras that the course file reserves for demonstrations.
int ShotBank::startCourseDemo(ShotRace *race) {
    RaceCourse *course = race->course;
    int index = demoCamera;
    DesignerCamera *camera = &channels[0].designer;
    ShotState *state = &channels[0].selection;
    if (course->data->cameras->secondaryCount <= 0) return 0;
    reinterpret_cast<CameraDirectorState *>(this)->reset();
    demoActive = 1;
    channels[0].view = camera;
    camera->start(state, -1, course, &course->data->cameras->secondary[index], index);
    camera->tracking = 0;
    return 1;
}

// Shows each demonstration camera for four seconds before moving to the next.
void ShotBank::advanceCourseDemo(ShotRace *race) {
    DesignerCamera *camera = &channels[0].designer;
    ShotState *state = &channels[0].selection;
    int control = channels[0].state;
    RaceCourse *course = race->course;
    int index = demoCamera;
    int count = course->data->cameras->secondaryCount;
    if (++demoFrame > 4 * VideoFrameRate) {
        if (++index >= count) index = 0;
        demoFrame = 0;
        demoCamera = index;
        channels[0].view = camera;
        mode = BlendViews;
        blend = 2.0f;
        camera->start(state, -1, course, &course->data->cameras->secondary[index], index);
        camera->tracking = 0;
    }
    stepVariableCamera(camera, race, reinterpret_cast<void *>(control), state, viewState);
}
