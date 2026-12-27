#include "core/camera/shot_state.h"
#include "core/graphics/ee_math.h"
#include "core/race/car_physics.h"
#include "core/race/loop_intervals.h"
#include "core/race/race_course.h"

extern "C" float cameraAtan2(float y, float x);

struct CameraRaceContext {
    char prefix[56];
    RaceCourse *course;
};

struct CameraTrackPosition {
    char prefix[56];
    float distance;
};

extern "C" {

float courseCameraPitch(float x, float y, float z) {
    return -cameraAtan2(y, EeMath::sqrt(x * x + z * z)) * 57.29578f;
}

float courseCameraYaw(float x, float, float z) {
    return (-cameraAtan2(x, z) + 3.1415927f) * 57.29578f;
}

} // extern "C"

int inShotWindow(CourseCamera *camera, float distance, float from, float to) {
    float progress = (distance - camera->start) / (camera->end - camera->start);
    return from <= progress && progress <= to;
}

CourseCamera *findShotCamera(CameraRaceContext *race, CameraTrackPosition *pos, int full) {
    CourseCamera *candidates[32];
    RaceCourse *course = race->course;
    float range = 0.6f;
    if (full) range = 1.0f;
    float distance = pos->distance;
    int count = course->collectCameras(candidates, 32, distance);
    for (int i = 0; i < count; ++i)
        if (inShotWindow(candidates[i], distance, 0.0f, range)) return candidates[i];
    return 0;
}

CourseCamera *findNextLapCamera(ShotRace *race, const ShotState *shot, int *outLap) {
    CourseCamera *candidates[32];
    RaceCourse *course = race->course;
    int span = course->cameraSpan();
    *outLap = -1;
    int lap = shot->lap + 1;
    for (int i = 0; i < span; ++i, ++lap) {
        if (lap > span) lap = 1;
        float distance = lap * course->length() + shot->progress;
        int count = course->collectCameras(candidates, 32, distance);
        for (int j = 0; j < count; ++j) {
            if (inShotWindow(candidates[j], distance, 0.0f, 0.6f)) {
                *outLap = lap;
                return candidates[j];
            }
        }
    }
    return 0;
}

// Finds a later camera that keeps the car in shot long enough and stands apart from the present one.
CourseCamera *findDistinctCamera(ShotRace *race, LoopIntervals *progress, int car, float seconds,
                                 CourseCamera *current, int *outLap) {
    CourseCamera *candidates[32];
    RaceCourse *course = race->course;
    int span = course->cameraSpan();
    float x = 0.0f;
    float z = 0.0f;
    *outLap = 0;
    if (current) {
        x = current->curves[4]->evaluate(0.0f);
        z = current->curves[6]->evaluate(0.0f);
    }
    int lap = progress->intervals[car].index + 1;
    seconds *= raceFramesPerSecond;
    for (int i = 0; i < span; ++i, ++lap) {
        if (lap > span) lap = 1;
        float distance = lap * course->length() + progress->intervals[car].end;
        float speed = progress->span(car);
        int count = course->collectCameras(candidates, 32, distance);
        for (int j = 0; j < count; ++j) {
            if (candidates[j] == current) continue;
            int usable = inShotWindow(candidates[j], distance, 0.0f, 0.8f) != 0;
            float frames;
            if (speed < 0.0f) {
                if (speed > -0.05f) speed = -0.05f;
                frames = -(distance - candidates[j]->start);
            } else {
                if (speed < 0.05f) speed = 0.05f;
                frames = candidates[j]->end - distance;
            }
            frames /= speed;
            if (frames < 0.01f) frames = 0.01f;
            if (frames < seconds) usable = 0;
            if (current) {
                float dx = candidates[j]->curves[4]->evaluate(0.0f) - x;
                float dz = candidates[j]->curves[6]->evaluate(0.0f) - z;
                if (dx * dx + dz * dz < 225.0f) usable = 0;
            }
            if (usable) {
                *outLap = lap;
                return candidates[j];
            }
        }
    }
    return 0;
}
